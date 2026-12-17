#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace trg::update {

// The <name>.app a program runs from, given the folder of its executable (<name>.app/Contents/MacOS); empty when the
// program does not run from an app bundle (a build tree, for example).
std::filesystem::path AppBundleOfInstallDir(const std::filesystem::path& install_dir);

// Replaces the installed app bundle with the one inside a downloaded disk image, then starts it with the given
// arguments once the process `wait_for_exit` (0: none) has ended, so the new app never runs beside the old one. The
// caller has already checked the image against a trusted SHA-256. The image is only accepted when it holds exactly
// one app with the installed app's bundle identifier, a valid code signature and a program that can run. Any
// failure leaves the installed app as it was. macOS only.
bool ApplyAppBundleUpdate(const std::filesystem::path& disk_image, const std::filesystem::path& installed_app,
                          const std::vector<std::string>& arguments, unsigned long wait_for_exit, std::string& error);

}  // namespace trg::update
