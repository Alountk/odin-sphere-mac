// T10.c (odin-sphere-mac, GPL-2.0-or-later): bridge between the loader and the static
// recompiler (see recomp_host.h). The recompiler runtime lives in recomp/runtime/ and is
// linked in as dcp_rt; the recompiled eboot shards (build/recomp-eboot/, generated from the
// user's own dump) define dcp_register_eboot when OSL_RECOMP_EBOOT is set.
#include "recomp_host.h"

#include <cstdio>
#include <cstdint>
#include <array>
#include <cstdlib>
#include <utility>
#include <string>
#if defined(OSL_RECOMP_DYLIB)
#include <dlfcn.h>
#endif

#include "dcp_rt.h"
#include "dcp_dispatch.h"
#include "dcp_foreign.h"

#if defined(OSL_RECOMP_DYLIB)
// The translated game is a library built on the player's Mac (launcher/game_build.cpp); the entry points are looked up in
// it. The library finds the runtime (dcp::rt::*) in this executable, which exports it.
namespace {
using RegisterFn = void (*)(unsigned long long, unsigned long long);
std::string g_library_path;  // set by recomp_set_game_library; empty: OSL_GAME_LIBRARY
void *g_library = nullptr;
RegisterFn g_register_eboot, g_register_libc, g_register_fios2;

void load_game_library() {
    if (g_library) return;
    const char *path = !g_library_path.empty() ? g_library_path.c_str() : std::getenv("OSL_GAME_LIBRARY");
    if (!path || !*path) {
        std::fprintf(stderr, "recomp: no translated game library was given\n");
        return;
    }
    // RTLD_NOW: an unresolved runtime symbol fails here, with its name, instead of in the middle of the game.
    g_library = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!g_library) {
        std::fprintf(stderr, "recomp: cannot load %s: %s\n", path, dlerror());
        return;
    }
    g_register_eboot = (RegisterFn)dlsym(g_library, "dcp_register_eboot");
    g_register_libc = (RegisterFn)dlsym(g_library, "dcp_register_libc");
    g_register_fios2 = (RegisterFn)dlsym(g_library, "dcp_register_fios2");
    std::printf("recomp: loaded the translated game library %s\n", path);
}
}  // namespace
#define OSL_HAVE_EBOOT (g_register_eboot != nullptr)
#define OSL_HAVE_LIBC (g_register_libc != nullptr)
#define OSL_HAVE_FIOS2 (g_register_fios2 != nullptr)
#define OSL_REGISTER_EBOOT(b, n) g_register_eboot(b, n)
#define OSL_REGISTER_LIBC(b, n) g_register_libc(b, n)
#define OSL_REGISTER_FIOS2(b, n) g_register_fios2(b, n)
#else
#if defined(OSL_RECOMP_EBOOT)
// Defined by the recompiled eboot shards (build/recomp-eboot/eboot_table.cpp).
extern "C" void dcp_register_eboot(unsigned long long img_base, unsigned long long img_size);
#endif
#if defined(OSL_RECOMP_LIBC)
extern "C" void dcp_register_libc(unsigned long long img_base, unsigned long long img_size);
#endif
#if defined(OSL_RECOMP_FIOS2)
extern "C" void dcp_register_fios2(unsigned long long img_base, unsigned long long img_size);
#endif
static void load_game_library() {}
#if defined(OSL_RECOMP_EBOOT)
#define OSL_HAVE_EBOOT true
#define OSL_REGISTER_EBOOT(b, n) dcp_register_eboot(b, n)
#else
#define OSL_HAVE_EBOOT false
#define OSL_REGISTER_EBOOT(b, n) ((void)0)
#endif
#if defined(OSL_RECOMP_LIBC)
#define OSL_HAVE_LIBC true
#define OSL_REGISTER_LIBC(b, n) dcp_register_libc(b, n)
#else
#define OSL_HAVE_LIBC false
#define OSL_REGISTER_LIBC(b, n) ((void)0)
#endif
#if defined(OSL_RECOMP_FIOS2)
#define OSL_HAVE_FIOS2 true
#define OSL_REGISTER_FIOS2(b, n) dcp_register_fios2(b, n)
#else
#define OSL_HAVE_FIOS2 false
#define OSL_REGISTER_FIOS2(b, n) ((void)0)
#endif
#endif
extern "C" uintptr_t runtime_guest_tls_base(void);  // runtime_thread.c (macOS): the host thread's guest TCB

namespace {

// Runs the recompiled guest code at image offset `off` with SysV arguments a0..a2 in rdi..rdx
// on a 16-byte-aligned stack whose top word holds the zero return address of the entry.
// Returns the guest's rax. g_current_ctx is saved and restored so nested host calls (module
// initializers inside foreign services, and vice versa) compose.
dcp::rt::u64 call_guest_at(void *image, dcp::rt::u64 off, dcp::rt::u64 a0, dcp::rt::u64 a1,
                           dcp::rt::u64 a2, void *stack_top) {
    dcp::rt::Ctx c{};
    c.tls_base = runtime_guest_tls_base();  // the calling host thread's guest TCB (fs:/gs: operands)
    dcp::rt::u64 sp = (dcp::rt::u64)(uintptr_t)stack_top & ~15ull;
    sp -= 8;
    dcp::rt::st<dcp::rt::u64>(sp, 0);  // the entry's return address: returning leaves the guest
    c.r[dcp::rt::RSP] = sp;
    c.r[dcp::rt::RDI] = a0;
    c.r[dcp::rt::RSI] = a1;
    c.r[dcp::rt::RDX] = a2;
    dcp::rt::Ctx *prev = dcp::rt::g_current_ctx;
    dcp::rt::g_current_ctx = &c;
    dcp::rt::call_ind(&c, (dcp::rt::u64)(uintptr_t)image + off);
    dcp::rt::g_current_ctx = prev;
    return c.r[dcp::rt::RAX];
}

}  // namespace

namespace {

// A site hook has no argument saying which site called it, so each site gets its own function over its own entry.
constexpr size_t kMaxResolutionSites = 32;
OslSiteWrite g_resolution_writes[kMaxResolutionSites];

template <size_t Index>
dcp::rt::u64 resolution_hook(dcp::rt::Ctx *c) {
    osl_site_execute(&g_resolution_writes[Index], c->r);
    return 1;  // the instruction is done: leave for its skip label
}

template <size_t... Index>
constexpr std::array<dcp::rt::SiteHook, sizeof...(Index)> resolution_hooks(std::index_sequence<Index...>) {
    return {&resolution_hook<Index>...};
}

}  // namespace

extern "C" int recomp_apply_resolution(const OslResolutionSite *sites, size_t count, const OslResolution *resolution,
                                       char *error, size_t error_size) {
    static const auto hooks = resolution_hooks(std::make_index_sequence<kMaxResolutionSites>{});
    const auto fail = [&](const char *what, uint32_t offset) {
        std::snprintf(error, error_size, "render resolution: %s at image offset 0x%x", what, (unsigned)offset);
        return 0;
    };
    if (count > kMaxResolutionSites) return fail("too many sites", 0);
    OslSiteWrite writes[kMaxResolutionSites];
    for (size_t i = 0; i < count; ++i)
        if (!osl_site_prepare(&sites[i], resolution, &writes[i])) return fail("a site the host cannot do", sites[i].offset);
    size_t installed = 0;
    for (; installed < count; ++installed) {
        g_resolution_writes[installed] = writes[installed];
        if (!dcp::rt::set_site_hook("eboot", sites[installed].offset, hooks[installed])) break;
    }
    if (installed < count) {
        const uint32_t offset = sites[installed].offset;
        for (size_t i = 0; i < installed; ++i) dcp::rt::set_site_hook("eboot", sites[i].offset, nullptr);
        return fail("the translated game has no hook", offset);
    }
    std::printf("recomp: the render resolution is done at %zu sites of the translated game\n", count);
    return 1;
}

void recomp_prepare(void *image, uint64_t size) {
    static bool done = false;  // idempotent: the loader may call this again on re-entry
    if (done) return;
    done = true;
    load_game_library();
    if (OSL_HAVE_EBOOT) {
        OSL_REGISTER_EBOOT((unsigned long long)(uintptr_t)image, (unsigned long long)size);
    } else {
        std::fprintf(stderr, "recomp: warning: no recompiled eboot linked yet\n");
    }
    dcp::rt::set_foreign_diagnostics((dcp::rt::u64)(uintptr_t)image, (dcp::rt::u64)size);
    dcp::rt::install_generic_foreign();
    std::printf("recomp: registered the eboot image (%llu bytes) and the host-service handler\n",
                (unsigned long long)size);
}

void recomp_register_module(unsigned index, void *base, uint64_t size) {
    const unsigned long long b = (unsigned long long)(uintptr_t)base, n = (unsigned long long)size;
    if (index == 0 && OSL_HAVE_LIBC) {
        OSL_REGISTER_LIBC(b, n);
        std::printf("recomp: registered module 0 (libc) at %p, %llu bytes\n", base, n);
        return;
    }
    if (index == 1 && OSL_HAVE_FIOS2) {
        OSL_REGISTER_FIOS2(b, n);
        std::printf("recomp: registered module 1 (Fios2) at %p, %llu bytes\n", base, n);
        return;
    }
    std::fprintf(stderr, "recomp: warning: no recompiled artifact for linked module %u\n", index);
}

uint64_t recomp_call_guest_function(void *fn, uint64_t arg0, void *stack_top) {
    return call_guest_at(nullptr, (dcp::rt::u64)(uintptr_t)fn, arg0, 0, 0, stack_top);
}

int recomp_module_init(void *image, uint64_t init_off, void *stack_top) {
    return (int)call_guest_at(image, init_off, 0, 0, 0, stack_top);
}

void recomp_enter_guest(void *image, uint64_t entry_off, void *params, void (*exit_cb)(void),
                        void *stack_top) {
    std::printf("Entering recompiled guest code at guest offset 0x%llx\n",
                (unsigned long long)entry_off);
    call_guest_at(image, entry_off, (dcp::rt::u64)(uintptr_t)params,
                  (dcp::rt::u64)(uintptr_t)exit_cb, 0, stack_top);
}

void recomp_set_game_library(const char *path) {
#if defined(OSL_RECOMP_DYLIB)
    g_library_path = path ? path : "";
#else
    (void)path;
#endif
}
