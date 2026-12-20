// The player's translated game as a cache: one library per combination of the game files, the translator, the runtime
// headers and the compiler. It lives under the player's data folder (<data>/translated/<key>/), is rebuilt when any of
// them changes or the library is damaged, and old ones are removed. macOS only; see game_build.h for the build itself.
#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "game_build.h"

namespace osl {

struct GameLibraryInputs {
    std::filesystem::path app0;         // the prepared game folder: eboot.bin and sce_module/libc.prx, libSceFios2.prx
    std::filesystem::path translator;   // dcp_recompile
    std::filesystem::path runtime_dir;  // the folder with dcp_rt.h
    std::filesystem::path cache_root;   // <data>/translated
    GameToolchain toolchain;
    std::string compiler_version;       // GameToolchainVersion(toolchain)
    std::string eboot_patches;          // the patch list the eboot is translated with (ResolutionSiteListOfImageDir)
};

// eboot (8 shards), libc (4) and Fios2 (4) from the prepared game folder; the eboot is translated with `eboot_patches`
// (empty for none), and the list is part of the library key, so every caller states it.
std::vector<GameModule> GameLibraryModules(const std::filesystem::path& app0, const std::string& eboot_patches);

// Hex SHA-256 of everything the library depends on; empty when one of the files cannot be read.
std::string GameLibraryKey(const GameLibraryInputs& inputs);

enum class GameLibraryState {
    kReady,      // built for these inputs and intact
    kMissing,    // nothing built for these inputs yet
    kDamaged,    // built, but the library is missing or does not match what was written
    kUnreadable, // an input cannot be read
};

struct GameLibraryCheck {
    GameLibraryState state = GameLibraryState::kMissing;
    std::filesystem::path library; // where it is, or will be
    std::string key;
};

GameLibraryCheck CheckGameLibrary(const GameLibraryInputs& inputs);

// The library for these inputs: the cached one when it is ready, otherwise built (with the hooks), recorded and swapped
// in, and the libraries of older inputs removed. A failed or cancelled build leaves the cache as it was.
GameBuildResult EnsureGameLibrary(const GameLibraryInputs& inputs, const GameBuildHooks& hooks = {});

// Where the translator and the runtime headers are: inside the app bundle (Contents/Helpers and
// Contents/Resources/recomp/runtime, next to the executable's Contents/MacOS) or, in a development build folder
// (build/cmake/<toolchain>/bin), the translator next to the executable and the headers in the repository.
struct GameTools {
    std::filesystem::path translator;
    std::filesystem::path runtime_dir;
};
std::optional<GameTools> FindGameTools(const std::filesystem::path& exe_dir);

// What to tell the player when preparing the game did not finish.
struct GameBuildMessage {
    std::string title;
    std::string text;
};
GameBuildMessage DescribeGameBuild(GameBuildStatus status);

} // namespace osl
