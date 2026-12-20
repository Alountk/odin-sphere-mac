#ifndef OSL_RELAUNCH_H
#define OSL_RELAUNCH_H

#ifdef __cplusplus
extern "C" {
#endif

/* macOS: the game runs inside the launcher's process, so closing the game ends the process and the launcher is gone.
 * This starts a small background shell that waits for process `pid` to end and then runs `executable` again with
 * `argv[1..argc-1]` and `--launcher`, so the launcher comes back. The shell does nothing when `settings_file` says
 * show_launcher is off (the player asked not to see it), or when the environment has OSL_NO_RELAUNCH set.
 * Returns 1 when the watcher was started, 0 otherwise (and always 0 off macOS). Nothing is printed. */
int osl_relaunch_when_done(int pid, const char *executable, int argc, char **argv, const char *settings_file);

#ifdef __cplusplus
}
#endif

#endif
