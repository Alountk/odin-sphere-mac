// The cache of the translated game: the key, the check, the rebuild rules and the cleanup, with a stand-in translator that
// counts its runs and the real command line tools.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <sys/stat.h>

#include "game_library.h"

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
    fs::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << text;
}

std::string ReadText(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
}

size_t Lines(const fs::path& path) {
    size_t count = 0;
    for (char c : ReadText(path)) {
        count += c == '\n';
    }
    return count;
}

// Behaves like dcp_recompile (see game_build_tests.cpp) and appends a line to runs.txt next to itself per module.
void MakeTranslator(const fs::path& script, bool fail) {
    WriteText(script,
              "#!/bin/sh\n"
              "echo run >> \"$(dirname \"$0\")/runs.txt\"\n"
              "echo \"$@\" >> \"$(dirname \"$0\")/args.txt\"\n"
              "out=\"$2\"; name=\"\"; shards=1\n"
              "shift 2\n"
              "while [ $# -gt 0 ]; do case \"$1\" in --name) name=\"$2\"; shift;; --shards) shards=\"$2\"; shift;; --patches) cp \"$2\" \"$(dirname \"$0\")/patches-seen.txt\"; shift;; esac; shift; done\n" +
                  std::string(fail ? "echo translator exploded >&2; exit 1\n" : "") +
              "i=0\n"
              "while [ $i -lt \"$shards\" ]; do\n"
              "  printf '#include \"dcp_rt.h\"\\nextern \"C\" int f_%s_%s(void) { return %s; }\\n' \"$name\" \"$i\" \"$i\" > \"$out/${name}_00$i.cpp\"\n"
              "  i=$((i + 1))\n"
              "done\n"
              "printf '#include \"dcp_rt.h\"\\nextern \"C\" void dcp_register_%s(unsigned long long b, unsigned long long s) { (void)b; (void)s; }\\n' \"$name\" > \"$out/${name}_table.cpp\"\n");
    chmod(script.c_str(), 0755);
}

struct Fixture {
    fs::path dir;
    GameLibraryInputs inputs;

    explicit Fixture(const char* name, bool failing = false) : dir(TempDir(name)) {
        WriteText(dir / "app0" / "eboot.bin", "eboot bytes");
        WriteText(dir / "app0" / "sce_module" / "libc.prx", "libc bytes");
        WriteText(dir / "app0" / "sce_module" / "libSceFios2.prx", "fios2 bytes");
        MakeTranslator(dir / "tools" / "dcp_recompile", failing);
        WriteText(dir / "runtime" / "dcp_rt.h", ReadText(fs::path(OSL_SOURCE_DIR) / "recomp" / "runtime" / "dcp_rt.h"));
        for (const char* name : {"dcp_abi.h", "dcp_dispatch.h", "dcp_foreign.h", "dcp_guest.h"}) {
            WriteText(dir / "runtime" / name, ReadText(fs::path(OSL_SOURCE_DIR) / "recomp" / "runtime" / name));
        }
        inputs.app0 = dir / "app0";
        inputs.translator = dir / "tools" / "dcp_recompile";
        inputs.runtime_dir = dir / "runtime";
        inputs.cache_root = dir / "data" / "translated";
        if (const auto toolchain = FindGameToolchain()) {
            inputs.toolchain = *toolchain;
            inputs.compiler_version = GameToolchainVersion(*toolchain);
        }
    }
    size_t TranslatorRuns() const { return Lines(dir / "tools" / "runs.txt"); }
};

void TestKey() {
    Fixture f("game-library-key");
    const std::string key = GameLibraryKey(f.inputs);
    CHECK(key.size() == 64);
    CHECK(GameLibraryKey(f.inputs) == key);

    WriteText(f.inputs.app0 / "eboot.bin", "eboot bytes!");
    CHECK(GameLibraryKey(f.inputs) != key);
    WriteText(f.inputs.app0 / "eboot.bin", "eboot bytes");
    CHECK(GameLibraryKey(f.inputs) == key);
    WriteText(f.inputs.app0 / "sce_module" / "libc.prx", "libc bytes!");
    CHECK(GameLibraryKey(f.inputs) != key);
    WriteText(f.inputs.app0 / "sce_module" / "libc.prx", "libc bytes");
    WriteText(f.inputs.app0 / "sce_module" / "libSceFios2.prx", "fios2 bytes!");
    CHECK(GameLibraryKey(f.inputs) != key);
    WriteText(f.inputs.app0 / "sce_module" / "libSceFios2.prx", "fios2 bytes");

    WriteText(f.inputs.translator, "#!/bin/sh\nexit 0\n");
    CHECK(GameLibraryKey(f.inputs) != key);
    MakeTranslator(f.inputs.translator, false);
    CHECK(GameLibraryKey(f.inputs) == key);

    WriteText(f.inputs.runtime_dir / "dcp_rt.h", ReadText(f.inputs.runtime_dir / "dcp_rt.h") + "\n// changed\n");
    CHECK(GameLibraryKey(f.inputs) != key);

    GameLibraryInputs other = f.inputs;
    other.compiler_version += " (another)";
    CHECK(GameLibraryKey(other) != GameLibraryKey(f.inputs));

    fs::remove(f.inputs.app0 / "sce_module" / "libc.prx");
    CHECK(GameLibraryKey(f.inputs).empty());
    CHECK(CheckGameLibrary(f.inputs).state == GameLibraryState::kUnreadable);
}

// The eboot is translated with the site list of the resolution sites, and the list is part of the library's key.
void TestEbootPatches() {
    Fixture f("game-library-patches");
    const std::string plain = GameLibraryKey(f.inputs);
    f.inputs.eboot_patches = "site 6ad688 be80070000 skip\n";
    const std::string patched = GameLibraryKey(f.inputs);
    CHECK(patched.size() == 64 && patched != plain);
    f.inputs.eboot_patches = "site 6ad688 be80070000 skip\nsite 6ad68d ba38040000 skip\n";
    CHECK(GameLibraryKey(f.inputs) != patched);

    f.inputs.eboot_patches = "site 6ad688 be80070000 skip\n";
    CHECK(EnsureGameLibrary(f.inputs).ok());
    CHECK(f.TranslatorRuns() == 3);
    CHECK(ReadText(f.dir / "tools" / "patches-seen.txt") == f.inputs.eboot_patches);
    size_t with_patches = 0;
    std::ifstream args(f.dir / "tools" / "args.txt");
    for (std::string line; std::getline(args, line);) {
        const bool eboot = line.find("--name eboot") != std::string::npos;
        const bool listed = line.find("--patches ") != std::string::npos;
        CHECK(eboot == listed); // only the eboot has a list
        with_patches += listed;
    }
    CHECK(with_patches == 1);
    CHECK(CheckGameLibrary(f.inputs).state == GameLibraryState::kReady);
    f.inputs.eboot_patches.clear();
    CHECK(CheckGameLibrary(f.inputs).state == GameLibraryState::kMissing); // another list is another library
}

void TestBuildsOnceThenUsesTheCache() {
    Fixture f("game-library-cache");
    CHECK(CheckGameLibrary(f.inputs).state == GameLibraryState::kMissing);

    GameBuildResult first = EnsureGameLibrary(f.inputs);
    CHECK(first.ok());
    CHECK(f.TranslatorRuns() == 3);
    const GameLibraryCheck check = CheckGameLibrary(f.inputs);
    CHECK(check.state == GameLibraryState::kReady);
    CHECK(check.library == first.library);
    CHECK(fs::exists(first.library));
    CHECK(first.library.parent_path().parent_path() == f.inputs.cache_root);

    bool phase_called = false;
    GameBuildHooks hooks;
    hooks.phase = [&](const char*) { phase_called = true; };
    const GameBuildResult second = EnsureGameLibrary(f.inputs, hooks);
    CHECK(second.ok() && second.library == first.library);
    CHECK(!phase_called);
    CHECK(f.TranslatorRuns() == 3); // not translated again
}

void TestDamagedLibraryIsRebuilt() {
    Fixture f("game-library-damaged");
    const GameBuildResult first = EnsureGameLibrary(f.inputs);
    CHECK(first.ok());
    // A truncated library, and one with the same size but other bytes.
    fs::resize_file(first.library, fs::file_size(first.library) / 2);
    CHECK(CheckGameLibrary(f.inputs).state == GameLibraryState::kDamaged);
    GameBuildResult again = EnsureGameLibrary(f.inputs);
    CHECK(again.ok());
    CHECK(f.TranslatorRuns() == 6);
    CHECK(CheckGameLibrary(f.inputs).state == GameLibraryState::kReady);

    {
        std::fstream file(again.library, std::ios::in | std::ios::out | std::ios::binary);
        file.seekp(100);
        file.put('\x7f');
    }
    CHECK(CheckGameLibrary(f.inputs).state == GameLibraryState::kDamaged);
    fs::remove(again.library);
    CHECK(CheckGameLibrary(f.inputs).state == GameLibraryState::kDamaged);
    CHECK(EnsureGameLibrary(f.inputs).ok());
    CHECK(CheckGameLibrary(f.inputs).state == GameLibraryState::kReady);
}

void TestChangedInputsRebuildAndCleanUp() {
    Fixture f("game-library-changed");
    const GameBuildResult first = EnsureGameLibrary(f.inputs);
    CHECK(first.ok());
    WriteText(f.inputs.app0 / "eboot.bin", "another eboot");
    CHECK(CheckGameLibrary(f.inputs).state == GameLibraryState::kMissing);
    const GameBuildResult second = EnsureGameLibrary(f.inputs);
    CHECK(second.ok());
    CHECK(second.library != first.library);
    CHECK(!fs::exists(first.library.parent_path())); // the old one is gone
    size_t entries = 0;
    for (const auto& entry : fs::directory_iterator(f.inputs.cache_root)) {
        (void)entry;
        ++entries;
    }
    CHECK(entries == 1);
}

// Two installed editions (USA and Europe) each keep their own library; a change to one only replaces that one's.
void TestTwoGamesKeepTheirLibraries() {
    Fixture f("game-library-two");
    GameLibraryInputs other = f.inputs;
    other.app0 = f.dir / "app0-europe";
    WriteText(other.app0 / "eboot.bin", "europe eboot bytes");
    WriteText(other.app0 / "sce_module" / "libc.prx", "libc bytes");
    WriteText(other.app0 / "sce_module" / "libSceFios2.prx", "fios2 bytes");
    const GameBuildResult usa = EnsureGameLibrary(f.inputs);
    const GameBuildResult europe = EnsureGameLibrary(other);
    CHECK(usa.ok() && europe.ok());
    CHECK(usa.library != europe.library);
    CHECK(CheckGameLibrary(f.inputs).state == GameLibraryState::kReady); // not removed by the other build
    CHECK(CheckGameLibrary(other).state == GameLibraryState::kReady);
    const size_t runs = f.TranslatorRuns();
    CHECK(EnsureGameLibrary(f.inputs).ok() && EnsureGameLibrary(other).ok());
    CHECK(f.TranslatorRuns() == runs); // both found in the cache, nothing translated again
    // The USA game changes: its old library goes, the Europe one stays.
    WriteText(f.inputs.app0 / "eboot.bin", "usa eboot changed");
    const GameBuildResult changed = EnsureGameLibrary(f.inputs);
    CHECK(changed.ok());
    CHECK(!fs::exists(usa.library.parent_path()));
    CHECK(CheckGameLibrary(other).state == GameLibraryState::kReady);
}

void TestFailedBuildLeavesTheCacheAsItWas() {
    Fixture f("game-library-failed");
    const GameBuildResult first = EnsureGameLibrary(f.inputs);
    CHECK(first.ok());
    WriteText(f.inputs.app0 / "eboot.bin", "another eboot");
    MakeTranslator(f.inputs.translator, true);
    const GameBuildResult failed = EnsureGameLibrary(f.inputs);
    CHECK(failed.status == GameBuildStatus::kTranslateFailed);
    CHECK(fs::exists(first.library)); // the previous library stays until a new one is built
    CHECK(CheckGameLibrary(f.inputs).state == GameLibraryState::kMissing);
}

void TestToolsAndMessages() {
    const fs::path dir = TempDir("game-library-tools");
    // A bundle: Contents/MacOS next to Contents/Helpers and Contents/Resources/recomp/runtime.
    WriteText(dir / "App.app" / "Contents" / "Helpers" / "dcp_recompile", "x");
    WriteText(dir / "App.app" / "Contents" / "Resources" / "recomp" / "runtime" / "dcp_rt.h", "x");
    fs::create_directories(dir / "App.app" / "Contents" / "MacOS");
    auto tools = FindGameTools(dir / "App.app" / "Contents" / "MacOS");
    CHECK(tools.has_value());
    if (tools) {
        CHECK(fs::weakly_canonical(tools->translator) == fs::weakly_canonical(dir / "App.app" / "Contents" / "Helpers" / "dcp_recompile"));
    }
    // A development build folder: the translator beside the executable, the headers in the repository four levels up.
    WriteText(dir / "repo" / "build" / "cmake" / "macos-arm64" / "bin" / "dcp_recompile", "x");
    WriteText(dir / "repo" / "recomp" / "runtime" / "dcp_rt.h", "x");
    tools = FindGameTools(dir / "repo" / "build" / "cmake" / "macos-arm64" / "bin");
    CHECK(tools.has_value());
    // Nothing there.
    fs::create_directories(dir / "empty");
    CHECK(!FindGameTools(dir / "empty").has_value());

    for (const GameBuildStatus status :
         {GameBuildStatus::kBuilt, GameBuildStatus::kCancelled, GameBuildStatus::kNoToolchain, GameBuildStatus::kNoSpace,
          GameBuildStatus::kTranslateFailed, GameBuildStatus::kCompileFailed, GameBuildStatus::kLinkFailed,
          GameBuildStatus::kWriteFailed, GameBuildStatus::kGameFilesUnreadable}) {
        const GameBuildMessage message = DescribeGameBuild(status);
        CHECK(!message.title.empty() && !message.text.empty());
    }
    CHECK(DescribeGameBuild(GameBuildStatus::kNoToolchain).text.find("xcode-select --install") != std::string::npos);
}

} // namespace

int main() {
    TestToolsAndMessages();
    TestKey();
    TestEbootPatches();
    TestBuildsOnceThenUsesTheCache();
    TestDamagedLibraryIsRebuilt();
    TestChangedInputsRebuildAndCleanUp();
    TestTwoGamesKeepTheirLibraries();
    TestFailedBuildLeavesTheCacheAsItWas();
    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
