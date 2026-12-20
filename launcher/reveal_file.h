// Shows a file in Finder a moment later. Used when the browser opens at the same time and would cover Finder.
#pragma once

#include <filesystem>

namespace osl {

// macOS only: runs `open -R <file>` in the background after `delay_ms`. Does nothing elsewhere or when the file is missing.
void RevealFileLater(const std::filesystem::path& file, int delay_ms);

} // namespace osl
