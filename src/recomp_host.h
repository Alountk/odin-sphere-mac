/* T10.c (odin-sphere-mac, GPL-2.0-or-later): bridge between the loader and the static
 * recompiler. On arm64 the x86-64 eboot cannot run natively; the loader maps the image, then
 * registers it with the recompiler runtime and enters recompiled guest code through it.
 * C header: included from src/loader.c (C11) and defined in src/recomp_host.cpp (C++20). */
#ifndef OSL_RECOMP_HOST_H
#define OSL_RECOMP_HOST_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Names the library with the translated game (libosl_game.dylib, built on the player's Mac) that recomp_prepare loads.
 * Only a build with OSL_GAME_DYLIB uses it; the path must stay valid until recomp_prepare returns. Without a call, the
 * OSL_GAME_LIBRARY environment variable names it. */
void recomp_set_game_library(const char *path);

/* Idempotent. Registers the recompiled eboot entry table (when one is linked in), the
 * image bounds for foreign-call diagnostics and the generic host-service handler. */
void recomp_prepare(void *image, uint64_t size);

/* Registers the recompiled code of linked module `index` (link order: 0 = libc.prx, 1 = libSceFios2.prx)
 * mapped at `base` (`size` bytes). Modules without a recompiled artifact are reported and left unregistered. */
void recomp_register_module(unsigned index, void *base, uint64_t size);

/* Calls the guest function at host address `fn` (identity-mapped guest address) with one SysV argument on
 * a guest stack whose top is `stack_top`; returns the guest's rax. For thread entries and other callbacks
 * the host services used to call as native code. */
uint64_t recomp_call_guest_function(void *fn, uint64_t arg0, void *stack_top);

/* Runs the module initializer at guest image offset init_off on the guest main stack.
 * Returns the initializer's result (guest rax truncated to int). */
int recomp_module_init(void *image, uint64_t init_off, void *stack_top);

/* Enters the recompiled guest at guest image offset entry_off on the guest main stack:
 * guest(entry params, exit callback). Returns when the guest returns from entry. */
void recomp_enter_guest(void *image, uint64_t entry_off, void *params, void (*exit_cb)(void),
                        void *stack_top);

#ifdef __cplusplus
}
#endif

#endif /* OSL_RECOMP_HOST_H */
