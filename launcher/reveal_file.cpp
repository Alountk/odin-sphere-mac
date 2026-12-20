#include "reveal_file.h"

#include <string>
#include <system_error>

#ifdef __APPLE__
#include <spawn.h>
#include <sys/wait.h>
extern char** environ;
#endif

namespace osl {

void RevealFileLater(const std::filesystem::path& file, int delay_ms) {
#ifdef __APPLE__
    std::error_code ec;
    if (!std::filesystem::is_regular_file(file, ec)) return;
    const std::string seconds = std::to_string(delay_ms / 1000) + "." + std::to_string(1000 + delay_ms % 1000).substr(1);
    const std::string path = file.string();
    // The file name is an argument of the script, never part of its text.
    // The shell puts the wait in the background and ends at once, so it can be reaped here.
    char script[] = "( sleep \"$1\"; exec open -R \"$2\" ) >/dev/null 2>&1 &";
    char shell[] = "/bin/sh", flag[] = "-c", name[] = "sh";
    std::string delay_arg = seconds, file_arg = path;
    char* argv[] = {shell, flag, script, name, delay_arg.data(), file_arg.data(), nullptr};
    pid_t pid = 0;
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_addopen(&actions, 0, "/dev/null", 0, 0);
    posix_spawn_file_actions_addopen(&actions, 1, "/dev/null", 1, 0);
    posix_spawn_file_actions_addopen(&actions, 2, "/dev/null", 1, 0);
    posix_spawnattr_t attr;
    posix_spawnattr_init(&attr);
    posix_spawnattr_setflags(&attr, POSIX_SPAWN_SETSID);
    if (posix_spawn(&pid, shell, &actions, &attr, argv, environ) == 0) waitpid(pid, nullptr, 0);
    posix_spawnattr_destroy(&attr);
    posix_spawn_file_actions_destroy(&actions);
#else
    (void)file;
    (void)delay_ms;
#endif
}

} // namespace osl
