#include "game_library.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sys/sysctl.h>
#include <thread>

#include "crypto.h"

namespace fs = std::filesystem;

namespace osl {
namespace {

constexpr const char* kKeyVersion = "osl-game-library-1";
constexpr const char* kLibraryFile = "libosl_game.dylib";
constexpr const char* kManifestFile = "manifest.txt";
constexpr size_t kKeyDirChars = 24;

std::string Hex(const uint8_t (&digest)[32]) {
    static const char* digits = "0123456789abcdef";
    std::string text;
    for (const uint8_t byte : digest) {
        text += digits[byte >> 4];
        text += digits[byte & 15];
    }
    return text;
}

// Hex SHA-256 of a file, empty when it cannot be read.
std::string HashFile(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return {};
    }
    crypto::Sha256Stream stream;
    char buffer[1 << 16];
    while (file.read(buffer, sizeof(buffer)) || file.gcount() > 0) {
        if (!stream.Update(buffer, static_cast<size_t>(file.gcount()))) {
            return {};
        }
    }
    if (file.bad()) {
        return {};
    }
    uint8_t digest[32];
    return stream.Finish(digest) ? Hex(digest) : std::string();
}

fs::path KeyDir(const GameLibraryInputs& inputs, const std::string& key) { return inputs.cache_root / key.substr(0, kKeyDirChars); }

struct Manifest {
    std::string key;
    uintmax_t size = 0;
    std::string hash;
    std::string game; // the prepared game folder's name, one per installed edition: a library is kept for each
};

std::optional<Manifest> ReadManifest(const fs::path& dir) {
    std::ifstream file(dir / kManifestFile);
    Manifest manifest;
    std::string tag_key, tag_library;
    if (!(file >> tag_key >> manifest.key >> tag_library >> manifest.size >> manifest.hash) || tag_key != "key" || tag_library != "library") {
        return std::nullopt;
    }
    std::string tag_game;
    if (file >> tag_game >> manifest.game && tag_game != "game") {
        manifest.game.clear();
    }
    return manifest;
}

bool WriteManifest(const fs::path& dir, const std::string& key, const std::string& game) {
    std::error_code ec;
    const uintmax_t size = fs::file_size(dir / kLibraryFile, ec);
    const std::string hash = HashFile(dir / kLibraryFile);
    if (ec || hash.empty()) {
        return false;
    }
    std::ofstream file(dir / kManifestFile, std::ios::trunc);
    file << "key " << key << "\nlibrary " << size << " " << hash << "\ngame " << game << "\n";
    return static_cast<bool>(file.flush());
}

uint64_t HostMemoryBytes() {
    uint64_t bytes = 0;
    size_t size = sizeof(bytes);
    return sysctlbyname("hw.memsize", &bytes, &size, nullptr, 0) == 0 ? bytes : 0;
}

} // namespace

std::vector<GameModule> GameLibraryModules(const fs::path& app0, const std::string& eboot_patches) {
    return {{"eboot", app0 / "eboot.bin", 8, eboot_patches},
            {"libc", app0 / "sce_module" / "libc.prx", 4},
            {"fios2", app0 / "sce_module" / "libSceFios2.prx", 4}};
}

std::string GameLibraryKey(const GameLibraryInputs& inputs) {
    crypto::Sha256Stream stream;
    bool ok = true;
    const auto add = [&](const std::string& text) { ok = ok && stream.Update(text.data(), text.size()); };
    const auto add_file = [&](const std::string& label, const fs::path& path) {
        const std::string hash = HashFile(path);
        ok = ok && !hash.empty();
        add(label + " " + hash + "\n");
    };
    add(std::string(kKeyVersion) + "\n" + GameBuildRecipe() + "\n" + inputs.compiler_version + "\n");
    for (const GameModule& module : GameLibraryModules(inputs.app0, inputs.eboot_patches)) {
        add_file(module.name + " " + std::to_string(module.shards), module.file);
        if (!module.patches.empty()) {
            add("patches " + module.name + "\n" + module.patches);
        }
    }
    add_file("translator", inputs.translator);
    std::vector<fs::path> headers;
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(inputs.runtime_dir, ec)) {
        if (entry.is_regular_file() && entry.path().extension() == ".h") {
            headers.push_back(entry.path());
        }
    }
    ok = ok && !ec && !headers.empty();
    std::sort(headers.begin(), headers.end());
    for (const fs::path& header : headers) {
        add_file(header.filename().string(), header);
    }
    uint8_t digest[32];
    return ok && stream.Finish(digest) ? Hex(digest) : std::string();
}

GameLibraryCheck CheckGameLibrary(const GameLibraryInputs& inputs) {
    GameLibraryCheck check;
    check.key = GameLibraryKey(inputs);
    if (check.key.empty()) {
        check.state = GameLibraryState::kUnreadable;
        return check;
    }
    const fs::path dir = KeyDir(inputs, check.key);
    check.library = dir / kLibraryFile;
    std::error_code ec;
    if (!fs::exists(dir, ec)) {
        check.state = GameLibraryState::kMissing;
        return check;
    }
    const std::optional<Manifest> manifest = ReadManifest(dir);
    check.state = GameLibraryState::kDamaged;
    if (!manifest || manifest->key != check.key || !fs::is_regular_file(check.library, ec) ||
        fs::file_size(check.library, ec) != manifest->size || ec || HashFile(check.library) != manifest->hash) {
        return check;
    }
    check.state = GameLibraryState::kReady;
    return check;
}

std::optional<GameTools> FindGameTools(const fs::path& exe_dir) {
    std::error_code ec;
    const auto usable = [&](const fs::path& translator, const fs::path& runtime) -> std::optional<GameTools> {
        if (fs::is_regular_file(translator, ec) && fs::is_regular_file(runtime / "dcp_rt.h", ec)) {
            return GameTools{translator, runtime};
        }
        return std::nullopt;
    };
    if (auto bundle = usable(exe_dir / ".." / "Helpers" / "dcp_recompile", exe_dir / ".." / "Resources" / "recomp" / "runtime")) {
        return bundle;
    }
    return usable(exe_dir / "dcp_recompile", exe_dir / ".." / ".." / ".." / ".." / "recomp" / "runtime");
}

GameBuildMessage DescribeGameBuild(GameBuildStatus status) {
    switch (status) {
    case GameBuildStatus::kBuilt:
        return {"The game is ready", "The game was prepared for this Mac."};
    case GameBuildStatus::kCancelled:
        return {"Preparing the game was cancelled", "Press Play to start again. Nothing was changed."};
    case GameBuildStatus::kNoToolchain:
        return {"The Xcode command line tools are needed",
                "The game is prepared on this Mac the first time you play. Open Terminal, run xcode-select --install, and "
                "press Play again when it finishes."};
    case GameBuildStatus::kNoSpace:
        return {"Not enough free disk space", "Preparing the game needs about 1 GB free on the disk with your game folder."};
    case GameBuildStatus::kTranslateFailed:
    case GameBuildStatus::kCompileFailed:
    case GameBuildStatus::kLinkFailed:
        return {"Preparing the game failed",
                "The game files may not be a supported version, or the command line tools may be damaged. The log has the "
                "details."};
    case GameBuildStatus::kWriteFailed:
        return {"Preparing the game failed", "The prepared game could not be saved in your game folder. The log has the details."};
    case GameBuildStatus::kGameFilesUnreadable:
        return {"The game files cannot be read", "Install the game again from the Play page."};
    }
    return {"Preparing the game failed", "The log has the details."};
}

GameBuildResult EnsureGameLibrary(const GameLibraryInputs& inputs, const GameBuildHooks& hooks) {
    GameBuildResult result;
    const GameLibraryCheck check = CheckGameLibrary(inputs);
    if (check.state == GameLibraryState::kUnreadable) {
        result.status = GameBuildStatus::kGameFilesUnreadable;
        result.detail = "a game module or a tool file could not be read";
        return result;
    }
    if (check.state == GameLibraryState::kReady) {
        result.library = check.library;
        return result;
    }

    const fs::path dir = check.library.parent_path();
    GameBuildJob job;
    job.translator = inputs.translator;
    job.runtime_dir = inputs.runtime_dir;
    job.toolchain = inputs.toolchain;
    job.modules = GameLibraryModules(inputs.app0, inputs.eboot_patches);
    job.out_dir = dir;
    job.jobs = ChooseCompileJobs(static_cast<int>(std::thread::hardware_concurrency()), HostMemoryBytes());
    std::error_code ec;
    fs::create_directories(inputs.cache_root, ec);
    result = BuildGameLibrary(job, hooks);
    if (!result.ok()) {
        return result;
    }
    if (!WriteManifest(dir, check.key, inputs.app0.filename().string())) {
        fs::remove_all(dir, ec); // without its record the library would only be rebuilt next time
        result.status = GameBuildStatus::kWriteFailed;
        result.detail = "cannot record the translated library in " + dir.string();
        result.library.clear();
        return result;
    }
    // Libraries made for other inputs of this same game are of no use any more; those of another installed edition stay.
    const std::string game = inputs.app0.filename().string();
    for (const auto& entry : fs::directory_iterator(inputs.cache_root, ec)) {
        if (entry.path() == dir) {
            continue;
        }
        const std::optional<Manifest> other = ReadManifest(entry.path());
        if (!other || other->game.empty() || other->game == game) {
            fs::remove_all(entry.path(), ec);
        }
    }
    return result;
}

} // namespace osl
