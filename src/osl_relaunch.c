#include "osl_relaunch.h"

#ifdef __APPLE__
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

/* Arguments: $1 pid, $2 settings file, then the program and its arguments. The program and the file are arguments,
 * never part of the script text. The watcher goes to the background and the shell started here ends at once, so it can
 * be reaped without waiting for the game. */
static const char watcher[] =
    "( pid=$1; settings=$2; shift 2;"
    " while kill -0 \"$pid\" 2>/dev/null; do sleep 0.5; done;"
    " grep -Eiq '^[[:space:]]*show_launcher[[:space:]]*=[[:space:]]*(0|no|off|false)[[:space:]]*$' \"$settings\" 2>/dev/null && exit 0;"
    " exec \"$@\" ) </dev/null >/dev/null 2>&1 &";

int osl_relaunch_when_done(int pid, const char *executable, int argc, char **argv, const char *settings_file) {
    /* RecompLauncher ends the session when the program ends: a launcher that comes back would outlive it. */
    const char *managed = getenv("RECOMPLAUNCHER");
    if (getenv("OSL_NO_RELAUNCH") || (managed && !strcmp(managed,"1")) || !executable || !*executable || pid <= 0) return 0;
    char pid_text[24];
    snprintf(pid_text,sizeof(pid_text),"%d",pid);
    char *args[256];
    int n=0;
    args[n++]=(char *)"/bin/sh";
    args[n++]=(char *)"-c";
    args[n++]=(char *)watcher;
    args[n++]=(char *)"sh";
    args[n++]=pid_text;
    args[n++]=(char *)(settings_file ? settings_file : "");
    args[n++]=(char *)executable;
    for (int i=1;i<argc && n<250;++i) {
        if (!strcmp(argv[i],"--launcher") || !strcmp(argv[i],"--osl-skip-launcher")) continue;
        args[n++]=argv[i];
    }
    args[n++]=(char *)"--launcher";
    args[n]=NULL;
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_addopen(&actions,0,"/dev/null",0,0);
    posix_spawn_file_actions_addopen(&actions,1,"/dev/null",1,0);
    posix_spawn_file_actions_addopen(&actions,2,"/dev/null",1,0);
    posix_spawnattr_t attr;
    posix_spawnattr_init(&attr);
    posix_spawnattr_setflags(&attr,POSIX_SPAWN_SETSID);
    pid_t child=0;
    int started=posix_spawn(&child,"/bin/sh",&actions,&attr,args,environ)==0;
    if (started) waitpid(child,NULL,0);
    posix_spawnattr_destroy(&attr);
    posix_spawn_file_actions_destroy(&actions);
    return started;
}
#else
int osl_relaunch_when_done(int pid, const char *executable, int argc, char **argv, const char *settings_file) {
    (void)pid; (void)executable; (void)argc; (void)argv; (void)settings_file;
    return 0;
}
#endif
