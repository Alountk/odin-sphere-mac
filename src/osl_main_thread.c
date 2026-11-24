#include "osl_main_thread.h"
#include <pthread.h>
#include <stddef.h>

#ifdef __APPLE__
typedef struct Job { void (*fn)(void *); void *arg; int done; struct Job *next; } Job;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t wake = PTHREAD_COND_INITIALIZER;
static Job *head, *tail;
static pthread_t main_thread;
static int main_thread_known;

void osl_main_thread_serve(void) {
    pthread_mutex_lock(&lock);
    main_thread = pthread_self();
    main_thread_known = 1;
    for (;;) {
        while (!head) pthread_cond_wait(&wake, &lock);
        Job *job = head;
        head = job->next;
        if (!head) tail = NULL;
        pthread_mutex_unlock(&lock);
        job->fn(job->arg);
        pthread_mutex_lock(&lock);
        job->done = 1;
        pthread_cond_broadcast(&wake);
    }
}

void osl_main_thread_call(void (*fn)(void *), void *arg) {
    pthread_mutex_lock(&lock);
    if (!main_thread_known || pthread_equal(main_thread, pthread_self())) {
        pthread_mutex_unlock(&lock);
        fn(arg);
        return;
    }
    Job job = {fn, arg, 0, NULL};
    if (tail) tail->next = &job; else head = &job;
    tail = &job;
    pthread_cond_broadcast(&wake);
    while (!job.done) pthread_cond_wait(&wake, &lock);
    pthread_mutex_unlock(&lock);
}
#else
void osl_main_thread_serve(void) {}
void osl_main_thread_call(void (*fn)(void *), void *arg) { fn(arg); }
#endif
