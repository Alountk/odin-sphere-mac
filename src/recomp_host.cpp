// T10.c (odin-sphere-mac, GPL-2.0-or-later): bridge between the loader and the static
// recompiler (see recomp_host.h). The recompiler runtime lives in recomp/runtime/ and is
// linked in as dcp_rt; the recompiled eboot shards (build/recomp-eboot/, generated from the
// user's own dump) define dcp_register_eboot when OSL_RECOMP_EBOOT is set.
#include "recomp_host.h"

#include <cstdio>
#include <cstdint>

#include "dcp_rt.h"
#include "dcp_dispatch.h"
#include "dcp_foreign.h"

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

void recomp_prepare(void *image, uint64_t size) {
    static bool done = false;  // idempotent: the loader may call this again on re-entry
    if (done) return;
    done = true;
#if defined(OSL_RECOMP_EBOOT)
    dcp_register_eboot((unsigned long long)(uintptr_t)image, (unsigned long long)size);
#else
    (void)image;
    (void)size;
    std::fprintf(stderr, "recomp: warning: no recompiled eboot linked yet\n");
#endif
    dcp::rt::set_foreign_diagnostics((dcp::rt::u64)(uintptr_t)image, (dcp::rt::u64)size);
    dcp::rt::install_generic_foreign();
    std::printf("recomp: registered the eboot image (%llu bytes) and the host-service handler\n",
                (unsigned long long)size);
}

void recomp_register_module(unsigned index, void *base, uint64_t size) {
    const unsigned long long b = (unsigned long long)(uintptr_t)base, n = (unsigned long long)size;
    switch (index) {
#if defined(OSL_RECOMP_LIBC)
    case 0: dcp_register_libc(b, n); std::printf("recomp: registered module 0 (libc) at %p, %llu bytes\n", base, n); return;
#endif
#if defined(OSL_RECOMP_FIOS2)
    case 1: dcp_register_fios2(b, n); std::printf("recomp: registered module 1 (Fios2) at %p, %llu bytes\n", base, n); return;
#endif
    default: break;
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
