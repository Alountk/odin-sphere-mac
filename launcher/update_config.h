// The launcher's self-update: where the releases are published (this port's on macOS, the PC port's elsewhere) and how a release is installed.
#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "updater/update_controller.h"

namespace osl {

#ifdef __APPLE__
// The macOS port publishes its own releases.
inline constexpr char kReleasesUrl[] = "https://api.github.com/repos/Alountk/odin-sphere-mac/releases/latest";
inline constexpr char kDownloadUrlPrefix[] = "https://github.com/Alountk/odin-sphere-mac/releases/download/";
#else
inline constexpr char kReleasesUrl[] = "https://api.github.com/repos/saulob/odin-sphere-leifthrasir-pc/releases/latest";
inline constexpr char kDownloadUrlPrefix[] = "https://github.com/saulob/odin-sphere-leifthrasir-pc/releases/download/";
#endif
inline constexpr char kGameExecutable[] = "odin_sphere_leifthrasir.exe";
inline constexpr char kUpdaterExecutable[] = "trg-updater.exe";

// The ZIP holds exactly one folder with this name, and the release files inside it.
std::string WindowsPackageRoot(const trg::update::SemanticVersion& version);
std::string WindowsPackageName(const trg::update::SemanticVersion& version);
std::string WindowsChecksumName(const trg::update::SemanticVersion& version);
std::string LinuxPackageName(const trg::update::SemanticVersion& version);
std::string LinuxChecksumName(const trg::update::SemanticVersion& version);
// The macOS disk image and the SHA-256 file published next to it (tools/package-macos.sh writes both).
std::string MacPackageName(const trg::update::SemanticVersion& version);
std::string MacChecksumName(const trg::update::SemanticVersion& version);

// The updated program starts with the original arguments and the launcher shown (--launcher, never
// --osl-skip-launcher), so the player sees that the update worked.
std::vector<std::string> UpdateRestartArguments(std::vector<std::string> arguments);

// The ODIN_UPDATE_TEST_* overrides apply only while ODIN_UPDATE_TEST=1.
trg::update::UpdateConfig MakeUpdateConfig(const std::filesystem::path& install_dir, std::string_view current_version);

} // namespace osl
