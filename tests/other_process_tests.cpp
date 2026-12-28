// Whether another process runs this same executable: what guards the saves against a second copy of the game.
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

#include "other_process.h"

extern char** environ;

int main(int argc, char** argv) {
    if (argc > 1 && std::strcmp(argv[1], "--wait") == 0) {
        std::puts("ready");
        std::fflush(stdout);
        pause();
        return 0;
    }
#ifdef __APPLE__
    char path[4096];
    uint32_t size = sizeof(path);
    if (_NSGetExecutablePath(path, &size)) return 2;
    const std::filesystem::path self = std::filesystem::canonical(path);
#else
    const std::filesystem::path self = std::filesystem::read_symlink("/proc/self/exe");
#endif
    int failures = 0;
    const auto check = [&](bool ok, const char* what) {
        if (!ok) {
            ++failures;
            std::printf("FAIL: %s\n", what);
        }
    };
    check(!osl::OtherProcessRunning(self), "alone, no other copy");

    int ready[2];
    if (pipe(ready)) return 2;
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_adddup2(&actions, ready[1], STDOUT_FILENO);
    char wait_flag[] = "--wait";
    char* child_argv[] = {argv[0], wait_flag, nullptr};
    pid_t child = 0;
    if (posix_spawn(&child, self.c_str(), &actions, nullptr, child_argv, environ)) return 2;
    char byte = 0;
    if (read(ready[0], &byte, 1) != 1) return 2;
    check(osl::OtherProcessRunning(self), "a second copy is seen");
    check(osl::OtherCopyRunning(self), "and counts for the saves");
    check(!osl::OtherProcessRunning("/nonexistent/program"), "another program is not this one");
    kill(child, SIGKILL);
    waitpid(child, nullptr, 0);
    check(!osl::OtherProcessRunning(self), "gone once it ends");
    std::printf("5 checks, %d failures\n", failures);
    return failures ? 1 : 0;
}
