// The on-device game build: job count, toolchain lookup, and the whole translate / compile / link sequence with a stand-in
// translator that writes small shards (the real one is checked against the shards in use by tools/package-macos.sh's
// bundle check). Uses the real Xcode command line tools to compile and link.
#include <atomic>
#include <cstdio>
#include <dlfcn.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <sys/stat.h>

#include "game_build.h"

#ifndef OSL_SOURCE_DIR
#define OSL_SOURCE_DIR "."
#endif

namespace fs = std::filesystem;
using namespace osl;

namespace {

int g_checks = 0;
int g_failures = 0;

#define CHECK(condition)                                                                       \
    do {                                                                                       \
        ++g_checks;                                                                            \
        if (!(condition)) {                                                                    \
            ++g_failures;                                                                      \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition);                  \
        }                                                                                      \
    } while (0)

fs::path TempDir(const char* name) {
    const fs::path dir = fs::temp_directory_path() / "osl-tests" / name;
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    return dir;
}

void WriteText(const fs::path& path, const std::string& text) {
    std::ofstream(path, std::ios::binary) << text;
}

// A translator that behaves like dcp_recompile <module> <out_dir> --name N --shards K: it does not create out_dir, and
// writes K shards plus a table that registers the module. `mode` "fail" exits 1, "broken" writes invalid C++.
fs::path MakeTranslator(const fs::path& dir, const std::string& mode) {
    const fs::path script = dir / ("translator-" + mode + ".sh");
    WriteText(script,
              "#!/bin/sh\n"
              "out=\"$2\"; name=\"\"; shards=1\n"
              "shift 2\n"
              "while [ $# -gt 0 ]; do case \"$1\" in --name) name=\"$2\"; shift;; --shards) shards=\"$2\"; shift;; esac; shift; done\n"
              "[ -d \"$out\" ] || { echo \"cannot write $out\" >&2; exit 1; }\n"
              "[ \"" + mode + "\" = fail ] && { echo translator exploded >&2; exit 1; }\n"
              "i=0\n"
              "while [ $i -lt \"$shards\" ]; do\n"
              "  f=\"$out/${name}_00$i.cpp\"\n"
              "  if [ \"" + mode + "\" = broken ]; then echo 'this is not C++' > \"$f\"; else\n"
              "  printf '#include \"dcp_rt.h\"\\nextern \"C\" int f_%s_%s(void) { return %s; }\\n' \"$name\" \"$i\" \"$i\" > \"$f\"; fi\n"
              "  i=$((i + 1))\n"
              "done\n"
              "printf '#include \"dcp_rt.h\"\\nextern \"C\" void dcp_register_%s(unsigned long long b, unsigned long long s) { (void)b; (void)s; }\\n' \"$name\" > \"$out/${name}_table.cpp\"\n");
    chmod(script.c_str(), 0755);
    return script;
}

GameBuildJob MakeJob(const fs::path& dir, const std::string& mode) {
    GameBuildJob job;
    job.translator = MakeTranslator(dir, mode);
    job.runtime_dir = fs::path(OSL_SOURCE_DIR) / "recomp" / "runtime";
    const auto toolchain = FindGameToolchain();
    if (toolchain) {
        job.toolchain = *toolchain;
    }
    WriteText(dir / "eboot.bin", "x");
    WriteText(dir / "libc.prx", "x");
    job.modules = {{"eboot", dir / "eboot.bin", 3}, {"libc", dir / "libc.prx", 2}};
    job.out_dir = dir / "game-lib";
    job.jobs = 2;
    return job;
}

void TestJobs() {
    constexpr uint64_t kGiB = 1ull << 30;
    CHECK(ChooseCompileJobs(10, 64 * kGiB) == 10);
    CHECK(ChooseCompileJobs(10, 16 * kGiB) == 8);
    CHECK(ChooseCompileJobs(8, 8 * kGiB) == 3);
    CHECK(ChooseCompileJobs(8, 4 * kGiB) == 1);
    CHECK(ChooseCompileJobs(8, 2 * kGiB) == 1);
    CHECK(ChooseCompileJobs(0, 16 * kGiB) == 1);
}

void TestToolchain() {
    const auto toolchain = FindGameToolchain();
    CHECK(toolchain.has_value());
    if (toolchain) {
        CHECK(fs::exists(toolchain->clangxx));
        CHECK(fs::is_directory(toolchain->sdk));
    }
}

void TestBuilds() {
    const fs::path dir = TempDir("game-build-ok");
    GameBuildJob job = MakeJob(dir, "ok");
    std::vector<std::string> phases;
    uint64_t last = 0, total = 0;
    bool monotonic = true;
    GameBuildHooks hooks;
    hooks.phase = [&](const char* phase) { phases.push_back(phase); };
    hooks.progress = [&](uint64_t done, uint64_t all) {
        monotonic = monotonic && done >= last;
        last = done;
        total = all;
    };
    const GameBuildResult result = BuildGameLibrary(job, hooks);
    CHECK(result.ok());
    CHECK(result.library == job.out_dir / "libosl_game.dylib");
    CHECK(fs::exists(result.library));
    CHECK(phases == (std::vector<std::string>{"translating", "compiling", "linking"}));
    CHECK(monotonic && total == 7 && last == 7); // (3 shards + table) + (2 shards + table)
    CHECK(!fs::exists(fs::path(job.out_dir.string() + ".partial")));
    // Only the library stays: no shards, no objects.
    size_t files = 0;
    for (const auto& entry : fs::directory_iterator(job.out_dir)) {
        (void)entry;
        ++files;
    }
    CHECK(files == 1);
    void* handle = dlopen(result.library.c_str(), RTLD_LAZY | RTLD_LOCAL);
    CHECK(handle != nullptr);
    if (handle) {
        CHECK(dlsym(handle, "dcp_register_eboot") != nullptr);
        CHECK(dlsym(handle, "dcp_register_libc") != nullptr);
        CHECK(dlsym(handle, "f_eboot_2") != nullptr);
        dlclose(handle);
    }
    // Ad hoc signed, as the system requires for arm64 code.
    const std::string verify = "codesign --verify '" + result.library.string() + "' >/dev/null 2>&1";
    CHECK(std::system(verify.c_str()) == 0);
}

void TestFailuresKeepThePreviousLibrary() {
    for (const char* mode : {"fail", "broken"}) {
        const fs::path dir = TempDir(mode == std::string("fail") ? "game-build-fail" : "game-build-broken");
        GameBuildJob job = MakeJob(dir, mode);
        fs::create_directories(job.out_dir);
        WriteText(job.out_dir / "libosl_game.dylib", "previous");
        const GameBuildResult result = BuildGameLibrary(job);
        CHECK(!result.ok());
        CHECK(result.status == (mode == std::string("fail") ? GameBuildStatus::kTranslateFailed : GameBuildStatus::kCompileFailed));
        CHECK(!result.detail.empty());
        CHECK(mode != std::string("fail") || result.detail.find("translator exploded") != std::string::npos);
        CHECK(mode != std::string("broken") || result.detail.find("error") != std::string::npos);
        std::ifstream kept(job.out_dir / "libosl_game.dylib");
        std::string text((std::istreambuf_iterator<char>(kept)), {});
        CHECK(text == "previous");
        CHECK(!fs::exists(fs::path(job.out_dir.string() + ".partial")));
    }
}

void TestCancel() {
    const fs::path dir = TempDir("game-build-cancel");
    GameBuildJob job = MakeJob(dir, "ok");
    std::atomic<int> polls{0};
    GameBuildHooks hooks;
    hooks.cancelled = [&] { return ++polls > 3; };
    const GameBuildResult result = BuildGameLibrary(job, hooks);
    CHECK(result.status == GameBuildStatus::kCancelled);
    CHECK(!fs::exists(job.out_dir / "libosl_game.dylib"));
    CHECK(!fs::exists(fs::path(job.out_dir.string() + ".partial")));
}

void TestNoToolchain() {
    const fs::path dir = TempDir("game-build-notool");
    GameBuildJob job = MakeJob(dir, "ok");
    job.toolchain.clangxx = dir / "missing-clang++";
    const GameBuildResult result = BuildGameLibrary(job);
    CHECK(result.status == GameBuildStatus::kNoToolchain);
    CHECK(!fs::exists(job.out_dir));
}

} // namespace

int main() {
    TestJobs();
    TestToolchain();
    TestBuilds();
    TestFailuresKeepThePreviousLibrary();
    TestCancel();
    TestNoToolchain();
    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
