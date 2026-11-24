// SPDX-License-Identifier: GPL-2.0-or-later
// osl: macOS (Darwin) portability shim for Linux-only POSIX interfaces.
#pragma once

#if defined(__APPLE__)

#include <pthread.h>

/// macOS has no gettid(2): the mach port of the calling thread is unique among live threads and
/// is what every gettid() consumer here needs (log tags, crash reports, thread comparisons).
/// pthread_mach_thread_np is the supported interface — syscall(SYS_thread_selfid) is deprecated.
static inline unsigned long long osl_darwin_gettid(void) {
    return (unsigned long long)pthread_mach_thread_np(pthread_self());
}

#define gettid() osl_darwin_gettid()

#endif // __APPLE__
