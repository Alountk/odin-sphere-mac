// RecompLauncher (https://recomplauncher.com) starts this program with RECOMPLAUNCHER=1 and, when the release carries a
// recomplauncher.json, RECOMPLAUNCHER_DATA: the one folder the program may write to. Without them nothing changes.
#pragma once

#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>

namespace osl {

// The launcher keeps this program up to date and its data in one place: exactly "1", as the launcher documents.
inline bool ManagedByRecompLauncher(const char* value = std::getenv("RECOMPLAUNCHER")) {
    return value != nullptr && std::string_view(value) == "1";
}

// The data folder RecompLauncher chose; empty or unset means there is none.
inline std::optional<std::string> RecompLauncherData(const char* value = std::getenv("RECOMPLAUNCHER_DATA")) {
    if (value == nullptr || *value == '\0') {
        return std::nullopt;
    }
    return std::string(value);
}

} // namespace osl
