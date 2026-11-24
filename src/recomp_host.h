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

/* Idempotent. Registers the recompiled eboot entry table (when one is linked in), the
 * image bounds for foreign-call diagnostics and the generic host-service handler. */
void recomp_prepare(void *image, uint64_t size);

/* Registers the recompiled code of linked module `index` (link order: 0 = libc.prx, 1 = libSceFios2.prx)
 * mapped at `base` (`size` bytes). Modules without a recompiled artifact are reported and left unregistered. */
void recomp_register_module(unsigned index, void *base, uint64_t size);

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
