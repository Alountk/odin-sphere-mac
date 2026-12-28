/* T10.c (odin-sphere-mac, GPL-2.0-or-later): bridge between the loader and the static
 * recompiler. On arm64 the x86-64 eboot cannot run natively; the loader maps the image, then
 * registers it with the recompiler runtime and enters recompiled guest code through it.
 * C header: included from src/loader.c (C11) and defined in src/recomp_host.cpp (C++20). */
#ifndef OSL_RECOMP_HOST_H
#define OSL_RECOMP_HOST_H

#include <stddef.h>
#include <stdint.h>

#include "osl_cheats.h"
#include "osl_resolution.h"
#include "osl_title_menu_exit.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Names the library with the translated game (libosl_game.dylib, built on the player's Mac) that recomp_prepare loads.
 * Only a build with OSL_GAME_DYLIB uses it; the path is copied. Without a call, the
 * OSL_GAME_LIBRARY environment variable names it. */
void recomp_set_game_library(const char *path);

/* Idempotent. Registers the recompiled eboot entry table (when one is linked in), the
 * image bounds for foreign-call diagnostics and the generic host-service handler. */
void recomp_prepare(void *image, uint64_t size);

/* Gives the translated eboot the render resolution: at each site the game holds a size, the generated code skips the
 * instruction and the host does what it would have done with `resolution` (osl_site_execute). Call after recomp_prepare.
 * Returns 0 and a message in `error`, with no hook installed, when a site is not one the host can do or the translated
 * game has no hook there (a library built before the site list). Without a call the game keeps its native size. */
int recomp_apply_resolution(const OslResolutionSite *sites, size_t count, const OslResolution *resolution, char *error,
                            size_t error_size);

/* Gives the translated eboot its Infinite Health and Experience Multiplier hooks (osl_cheat_hook_sites): each site's
 * generated slot gets the host function that does what the x86 stub did. `flags` holds the cheats' switch bytes
 * (OSL_CHEAT_COUNT of them, then the multiplier's), kept by runtime_cheats; `image` is where the eboot is mapped.
 * Returns 0 and a message in `error`, with no hook installed, when the translated game has no hook at a site. Call after
 * recomp_prepare. */
int recomp_install_cheat_hooks(const OslCheatHookSite *sites, size_t count, const unsigned char *image, volatile uint8_t *flags,
                               char *error, size_t error_size);

/* Gives the translated eboot its title menu Exit Game (osl_title_exit_translated): installs the site hooks and switches
 * the byte patches on. Returns 0 and a message in `error`, with nothing changed, when the translated game lacks a site.
 * The caller writes the row variants into the image. Call after recomp_prepare. */
int recomp_install_title_exit(const OslTitleExitTranslated *plan, char *error, size_t error_size);

/* Switches a patch of the translated eboot (a translator `bytes` or whole-instruction patch) by the image offset it was
 * listed with. 0 when the translated game holds no such patch. */
int recomp_set_patch(uint64_t image_offset, int on);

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
