// T10.c: implementation of the generic foreign call (see dcp_foreign.h).
#include "dcp_foreign.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "dcp_dispatch.h"

namespace dcp::rt {
namespace {

u64 g_img_base = 0, g_img_size = 0;

void generic_foreign(Ctx* c, u64 target) {
    if (g_img_size && target >= g_img_base && target < g_img_base + g_img_size && !find_function(target)) {
        std::fprintf(stderr, "recomp: call into the image at offset 0x%llx, which is not a recompiled function entry\n",
                     (unsigned long long)(target - g_img_base));
        std::fprintf(stderr, "recomp: rdi=0x%llx rsi=0x%llx rax=0x%llx; guest return addresses (image offsets):",
                     (unsigned long long)c->r[RDI], (unsigned long long)c->r[RSI], (unsigned long long)c->r[RAX]);
        for (int i = 0; i < 16; ++i) {
            u64 v;
            std::memcpy(&v, reinterpret_cast<const void*>(c->r[RSP] + 8 * i), sizeof v);
            if (v >= g_img_base && v < g_img_base + g_img_size) std::fprintf(stderr, " 0x%llx", (unsigned long long)(v - g_img_base));
        }
        std::fprintf(stderr, "\n");
        std::fflush(nullptr);
        std::abort();
    }
    // Integer arguments 7..10 live on the guest stack above the return address ([rsp+8], ...); the host
    // ABI takes them in x6/x7 and its own stack (arm64) or on its stack (x86-64) from the same list.
    using Service = u64 (*)(u64, u64, u64, u64, u64, u64, u64, u64, u64, u64, double, double, double, double,
                            double, double, double, double);
    u64 stk[4];
    std::memcpy(stk, reinterpret_cast<const void*>(c->r[RSP] + 8), sizeof stk);
    double fp[8];
    for (int i = 0; i < 8; ++i) std::memcpy(&fp[i], &c->x[i].q, sizeof fp[0]);
    struct Scope {  // the host service may call back into guest code (call_guest)
        Ctx* prev;
        explicit Scope(Ctx* x) : prev(g_current_ctx) { g_current_ctx = x; }
        ~Scope() { g_current_ctx = prev; }
    } scope(c);
    const u64 ret = reinterpret_cast<Service>(target)(c->r[RDI], c->r[RSI], c->r[RDX], c->r[RCX], c->r[R8], c->r[R9],
                                                      stk[0], stk[1], stk[2], stk[3], fp[0], fp[1], fp[2], fp[3], fp[4], fp[5], fp[6], fp[7]);
    c->r[RAX] = ret;
    c->r[RSP] += 8;  // the callee's ret: the guest return address is popped, execution resumes after the call
}

}  // namespace

void unsupported_insn(u64 va) {
    std::fprintf(stderr, "recomp: unsupported instruction executed at module-relative VA 0x%llx\n", (unsigned long long)va);
    std::fflush(stderr);
    __builtin_trap();
}

void set_foreign_diagnostics(u64 image_base, u64 image_size) {
    g_img_base = image_base;
    g_img_size = image_size;
}

void install_generic_foreign() { set_foreign_handler(generic_foreign); }

}  // namespace dcp::rt
