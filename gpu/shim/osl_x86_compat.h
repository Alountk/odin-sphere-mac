// osl: the x86 intrinsic surface this codebase uses, with arm64 stand-ins for the Darwin arm64
// target (D6). Every use of these intrinsics here is timing stats or a spin hint, never semantics:
// the stand-ins only need a monotonic counter (cntvct_el0, frequency-invariant; callers that need
// a frequency calibrate it) and a yield hint.
#pragma once

#if defined(__x86_64__) || defined(__i386__)
#include <x86intrin.h>
#else
#include <stdint.h>
static inline uint64_t osl_arm_tsc(void) {
    uint64_t v;
    __asm__ __volatile__("mrs %0, cntvct_el0" : "=r"(v));
    return v;
}
static inline void osl_arm_pause(void) {
    __asm__ __volatile__("yield" ::: "memory");
}
#define __rdtsc() osl_arm_tsc()
#define __builtin_ia32_pause() osl_arm_pause()
#endif
