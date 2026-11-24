/* Main-thread jobs (macOS). Cocoa windows, and the SDL video subsystem behind them, only work on the
 * process main thread, but the guest and its loader run on a worker thread there (loader.c). The worker
 * hands the launcher and the window loop to the main thread through this queue. */
#ifndef OSL_MAIN_THREAD_H
#define OSL_MAIN_THREAD_H

#ifdef __cplusplus
extern "C" {
#endif

/* Main thread only: serves jobs until the process exits. Does not return. */
void osl_main_thread_serve(void);

/* Any thread: runs fn(arg) on the main thread and returns when it has finished. Called on the main
 * thread itself (or on a platform without the split) it simply calls fn. */
void osl_main_thread_call(void (*fn)(void *), void *arg);

#ifdef __cplusplus
}
#endif
#endif
