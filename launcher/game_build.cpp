#include "game_build.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstring>
#include <fstream>
#include <mutex>
#include <poll.h>
#include <spawn.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>

extern char** environ;

namespace fs = std::filesystem;

namespace osl {
namespace {

constexpr uint64_t kGiB = 1ull << 30;
constexpr uint64_t kMinFreeBytes = kGiB; // shards (~130 MB), objects (~120 MB) and the library, with room to spare
constexpr size_t kDetailBytes = 4000;
constexpr const char* kLibraryName = "libosl_game.dylib";
// Changes whenever the way shards are compiled or linked changes, so cached libraries made the old way are rebuilt.
constexpr const char* kRecipe = "game-build-1 c++20 O2 NDEBUG arm64 macos26.0 dynamic_lookup";

struct ProcessResult {
    int exit_code = -1; // -1: could not start, -2: stopped by the caller
    std::string output; // stdout and stderr together
};

std::string Tail(const std::string& text) {
    return text.size() <= kDetailBytes ? text : "..." + text.substr(text.size() - kDetailBytes);
}

// Runs argv[0] with its output captured. `stop` is polled while it runs; when it turns true the process is killed.
ProcessResult RunProcess(const std::vector<std::string>& argv, const std::function<bool()>& stop) {
    ProcessResult result;
    int fds[2];
    if (pipe(fds) != 0) {
        return result;
    }
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_adddup2(&actions, fds[1], STDOUT_FILENO);
    posix_spawn_file_actions_adddup2(&actions, fds[1], STDERR_FILENO);
    posix_spawn_file_actions_addclose(&actions, fds[0]);
    posix_spawn_file_actions_addclose(&actions, fds[1]);
    std::vector<char*> args;
    for (const std::string& arg : argv) {
        args.push_back(const_cast<char*>(arg.c_str()));
    }
    args.push_back(nullptr);
    pid_t pid = 0;
    const int spawned = posix_spawn(&pid, argv[0].c_str(), &actions, nullptr, args.data(), environ);
    posix_spawn_file_actions_destroy(&actions);
    close(fds[1]);
    if (spawned != 0) {
        close(fds[0]);
        result.output = std::string("cannot start ") + argv[0] + ": " + std::strerror(spawned);
        return result;
    }
    bool stopped = false;
    for (;;) {
        pollfd waiting{fds[0], POLLIN, 0};
        const int ready = poll(&waiting, 1, 50);
        if (ready > 0) {
            char buffer[4096];
            const ssize_t got = read(fds[0], buffer, sizeof(buffer));
            if (got <= 0) {
                break; // the process closed its output
            }
            result.output.append(buffer, static_cast<size_t>(got));
            if (result.output.size() > 4 * kDetailBytes) {
                result.output.erase(0, result.output.size() - 2 * kDetailBytes);
            }
        }
        if (stop && stop()) {
            stopped = true;
            kill(pid, SIGKILL);
            break;
        }
    }
    close(fds[0]);
    int status = 0;
    waitpid(pid, &status, 0);
    if (stopped) {
        result.exit_code = -2;
    } else {
        result.exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
    }
    return result;
}

std::string Trim(std::string text) {
    while (!text.empty() && (text.back() == '\n' || text.back() == '\r' || text.back() == ' ')) {
        text.pop_back();
    }
    return text;
}

std::vector<std::string> CommonFlags(const GameBuildJob& job) {
    return {"-arch", "arm64", "-mmacosx-version-min=26.0", "-isysroot", job.toolchain.sdk.string()};
}

struct Shard {
    fs::path source;
    fs::path object;
    uintmax_t size = 0;
};

class Staging {
public:
    explicit Staging(fs::path dir) : dir_(std::move(dir)) {}
    ~Staging() {
        if (!kept_) {
            std::error_code ec;
            fs::remove_all(dir_, ec);
        }
    }
    void Keep() { kept_ = true; }
    const fs::path& dir() const { return dir_; }

private:
    fs::path dir_;
    bool kept_ = false;
};

} // namespace

std::optional<GameToolchain> FindGameToolchain() {
    // xcode-select -p only reads the selection; xcrun and the /usr/bin shims could open an install dialog.
    if (RunProcess({"/usr/bin/xcode-select", "-p"}, {}).exit_code != 0) {
        return std::nullopt;
    }
    const ProcessResult compiler = RunProcess({"/usr/bin/xcrun", "--find", "clang++"}, {});
    const ProcessResult sdk = RunProcess({"/usr/bin/xcrun", "--show-sdk-path"}, {});
    if (compiler.exit_code != 0 || sdk.exit_code != 0) {
        return std::nullopt;
    }
    GameToolchain toolchain{Trim(compiler.output), Trim(sdk.output)};
    std::error_code ec;
    if (!fs::exists(toolchain.clangxx, ec) || !fs::is_directory(toolchain.sdk, ec)) {
        return std::nullopt;
    }
    return toolchain;
}

std::string GameToolchainVersion(const GameToolchain& toolchain) {
    const ProcessResult run = RunProcess({toolchain.clangxx.string(), "--version"}, {});
    return Trim(run.output) + "\n" + toolchain.sdk.string();
}

const char* GameBuildRecipe() { return kRecipe; }

int ChooseCompileJobs(int cores, uint64_t memory_bytes) {
    constexpr uint64_t kReserve = 3 * kGiB;
    constexpr uint64_t kPerJob = kGiB * 8 / 5; // 1.6 GB
    const uint64_t by_memory = memory_bytes > kReserve ? (memory_bytes - kReserve) / kPerJob : 0;
    const uint64_t jobs = std::min<uint64_t>(static_cast<uint64_t>(std::max(cores, 1)), by_memory);
    return static_cast<int>(std::max<uint64_t>(jobs, 1));
}

GameBuildResult BuildGameLibrary(const GameBuildJob& job, const GameBuildHooks& hooks) {
    GameBuildResult result;
    const auto fail = [&](GameBuildStatus status, std::string detail) {
        result.status = status;
        result.detail = std::move(detail);
        return result;
    };
    const auto phase = [&](const char* name) {
        if (hooks.phase) {
            hooks.phase(name);
        }
    };
    const auto cancelled = [&] { return hooks.cancelled && hooks.cancelled(); };

    std::error_code ec;
    if (!fs::exists(job.toolchain.clangxx, ec) || !fs::is_directory(job.toolchain.sdk, ec)) {
        return fail(GameBuildStatus::kNoToolchain, "the Xcode command line tools were not found");
    }

    const fs::path partial = job.out_dir.string() + ".partial";
    fs::remove_all(partial, ec);
    fs::create_directories(partial, ec);
    if (ec) {
        return fail(GameBuildStatus::kWriteFailed, "cannot create " + partial.string() + ": " + ec.message());
    }
    Staging staging(partial);
    const fs::space_info space = fs::space(partial, ec);
    if (!ec && space.available < kMinFreeBytes) {
        return fail(GameBuildStatus::kNoSpace, "only " + std::to_string(space.available >> 20) + " MB free");
    }

    // 1. Translate each module into shards.
    phase("translating");
    for (const GameModule& module : job.modules) {
        if (cancelled()) {
            return fail(GameBuildStatus::kCancelled, "");
        }
        const fs::path out = partial / module.name;
        fs::create_directories(out, ec);
        std::vector<std::string> command = {job.translator.string(), module.file.string(), out.string(), "--name", module.name,
                                            "--shards", std::to_string(module.shards)};
        if (!module.patches.empty()) {
            const fs::path list = partial / (module.name + ".patches");
            std::ofstream file(list, std::ios::binary | std::ios::trunc);
            file << module.patches;
            if (!file.flush()) {
                return fail(GameBuildStatus::kWriteFailed, "cannot write " + list.string());
            }
            command.insert(command.end(), {"--patches", list.string()});
        }
        const ProcessResult run = RunProcess(command, cancelled);
        if (run.exit_code == -2) {
            return fail(GameBuildStatus::kCancelled, "");
        }
        if (run.exit_code != 0) {
            return fail(GameBuildStatus::kTranslateFailed, module.name + ": " + Tail(run.output));
        }
    }

    // 2. Compile every shard, the biggest first so the last jobs are short.
    std::vector<Shard> shards;
    for (const GameModule& module : job.modules) {
        const fs::path object_dir = partial / "obj" / module.name;
        fs::create_directories(object_dir, ec);
        for (const auto& entry : fs::directory_iterator(partial / module.name, ec)) {
            if (entry.path().extension() == ".cpp") {
                shards.push_back({entry.path(), object_dir / (entry.path().stem().string() + ".o"), entry.file_size(ec)});
            }
        }
    }
    if (shards.empty()) {
        return fail(GameBuildStatus::kTranslateFailed, "the translator wrote no shards");
    }
    std::sort(shards.begin(), shards.end(), [](const Shard& a, const Shard& b) { return a.size != b.size ? a.size > b.size : a.source < b.source; });

    phase("compiling");
    const uint64_t total = shards.size();
    if (hooks.progress) {
        hooks.progress(0, total);
    }
    std::atomic<size_t> next{0};
    std::atomic<uint64_t> done{0};
    std::atomic<bool> stop{false};
    std::mutex failure_mutex;
    std::string failure;
    const auto worker = [&] {
        for (;;) {
            const size_t index = next.fetch_add(1);
            if (index >= shards.size() || stop) {
                return;
            }
            std::vector<std::string> argv = {job.toolchain.clangxx.string(), "-std=c++20", "-O2", "-DNDEBUG", "-w"};
            for (const std::string& flag : CommonFlags(job)) {
                argv.push_back(flag);
            }
            argv.insert(argv.end(), {"-I", job.runtime_dir.string(), "-c", shards[index].source.string(), "-o", shards[index].object.string()});
            const ProcessResult run = RunProcess(argv, [&] { return stop.load(); });
            if (run.exit_code != 0) {
                if (run.exit_code != -2) {
                    std::lock_guard<std::mutex> lock(failure_mutex);
                    if (failure.empty()) {
                        failure = shards[index].source.filename().string() + ": " + Tail(run.output);
                    }
                    stop = true;
                }
                return;
            }
            ++done;
        }
    };
    std::vector<std::thread> threads;
    const int count = std::max(1, std::min<int>(job.jobs, static_cast<int>(shards.size())));
    for (int i = 0; i < count; ++i) {
        threads.emplace_back(worker);
    }
    // The hooks are only called from this thread.
    uint64_t reported = 0;
    bool was_cancelled = false;
    while (!stop && done < total) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        if (cancelled()) {
            was_cancelled = true;
            stop = true;
        }
        const uint64_t now = done;
        if (hooks.progress && now != reported) {
            reported = now;
            hooks.progress(now, total);
        }
    }
    for (std::thread& thread : threads) {
        thread.join();
    }
    if (was_cancelled) {
        return fail(GameBuildStatus::kCancelled, "");
    }
    if (!failure.empty()) {
        return fail(GameBuildStatus::kCompileFailed, failure);
    }
    if (hooks.progress && done != reported) {
        hooks.progress(done, total);
    }

    // 3. Link the library next to the shards, then keep only it.
    phase("linking");
    if (cancelled()) {
        return fail(GameBuildStatus::kCancelled, "");
    }
    const fs::path library = partial / kLibraryName;
    std::vector<std::string> link = {job.toolchain.clangxx.string(), "-dynamiclib"};
    for (const std::string& flag : CommonFlags(job)) {
        link.push_back(flag);
    }
    // The runtime's own functions stay in the app; they resolve when the library is loaded.
    link.insert(link.end(), {"-undefined", "dynamic_lookup", "-install_name", std::string("@rpath/") + kLibraryName, "-o", library.string()});
    for (const Shard& shard : shards) {
        link.push_back(shard.object.string());
    }
    const ProcessResult linked = RunProcess(link, cancelled);
    if (linked.exit_code == -2) {
        return fail(GameBuildStatus::kCancelled, "");
    }
    if (linked.exit_code != 0 || !fs::exists(library, ec)) {
        return fail(GameBuildStatus::kLinkFailed, Tail(linked.output));
    }
    for (const GameModule& module : job.modules) {
        fs::remove_all(partial / module.name, ec);
    }
    fs::remove_all(partial / "obj", ec);

    // 4. Swap it in, keeping the previous one until the new one is in place.
    const fs::path old = job.out_dir.string() + ".old";
    fs::remove_all(old, ec);
    const bool had_previous = fs::exists(job.out_dir, ec);
    if (had_previous) {
        fs::rename(job.out_dir, old, ec);
        if (ec) {
            return fail(GameBuildStatus::kWriteFailed, "cannot replace " + job.out_dir.string() + ": " + ec.message());
        }
    }
    fs::rename(partial, job.out_dir, ec);
    if (ec) {
        const std::string why = ec.message();
        if (had_previous) {
            fs::rename(old, job.out_dir, ec);
        }
        return fail(GameBuildStatus::kWriteFailed, "cannot install " + job.out_dir.string() + ": " + why);
    }
    staging.Keep();
    fs::remove_all(old, ec);
    result.status = GameBuildStatus::kBuilt;
    result.library = job.out_dir / kLibraryName;
    return result;
}

} // namespace osl
