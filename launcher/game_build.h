// Translates the player's own game and compiles it into one library on their Mac (macOS only). The library is derived
// from the player's files: it is written under their data folder and never shipped. The translator (dcp_recompile) turns
// each module into C++ shards, the Xcode command line tools compile them in parallel, and the result is linked into
// libosl_game.dylib. Everything is staged in "<out_dir>.partial" and swapped in only when the library exists, so a
// failure or a cancel leaves the previous library as it was.
#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace osl {

enum class GameBuildStatus {
    kBuilt,
    kCancelled,
    kNoToolchain,     // the Xcode command line tools are not installed
    kNoSpace,
    kTranslateFailed,
    kCompileFailed,
    kLinkFailed,
    kWriteFailed,
    kGameFilesUnreadable, // a module of the game could not be read (game_library.h)
};

struct GameToolchain {
    std::filesystem::path clangxx;
    std::filesystem::path sdk;
};

// The Xcode command line tools' C++ compiler and SDK, or nothing when they are not installed. Never opens an install
// dialog.
std::optional<GameToolchain> FindGameToolchain();

// How many compilers to run at once: one per core, but each needs about 1.6 GB and about 3 GB stay free for the system.
int ChooseCompileJobs(int cores, uint64_t memory_bytes);

// What changes the translated library besides the game and the translator: the compiler (its --version text) and the
// way it is run. Part of the cache key (game_library.h).
std::string GameToolchainVersion(const GameToolchain& toolchain);
const char* GameBuildRecipe();

struct GameModule {
    std::string name;            // "eboot", "libc" or "fios2": the shards are <name>_NNN.cpp
    std::filesystem::path file;  // the module in the player's game folder
    int shards = 1;
    std::string patches;         // a dcp_recompile patch list (--patches); empty for none
};

struct GameBuildJob {
    std::filesystem::path translator;   // dcp_recompile
    std::filesystem::path runtime_dir;  // the folder with dcp_rt.h
    GameToolchain toolchain;
    std::vector<GameModule> modules;
    std::filesystem::path out_dir;      // receives libosl_game.dylib
    int jobs = 1;                       // see ChooseCompileJobs
};

struct GameBuildHooks {
    std::function<void(const char* phase)> phase;           // "translating", "compiling", "linking"
    std::function<void(uint64_t done, uint64_t total)> progress; // compile units
    std::function<bool()> cancelled;                         // true to stop
};

struct GameBuildResult {
    GameBuildStatus status = GameBuildStatus::kBuilt;
    std::string detail;                  // for the log: the failing command's output
    std::filesystem::path library;       // set when built
    bool ok() const { return status == GameBuildStatus::kBuilt; }
};

GameBuildResult BuildGameLibrary(const GameBuildJob& job, const GameBuildHooks& hooks = {});

} // namespace osl
