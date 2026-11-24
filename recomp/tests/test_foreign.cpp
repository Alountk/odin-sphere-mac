// T10.c (odin-sphere-mac, GPL-2.0-or-later): the generic foreign call marshals SysV arguments
// out of the guest Ctx, calls the host service and pops the guest return address.
#include <cstdio>
#include <cstring>

#include "dcp_dispatch.h"
#include "dcp_foreign.h"
#include "dcp_rt.h"

using namespace dcp::rt;

namespace {

u64 host_sum(u64 a, u64 b, u64 c, u64 d, u64 e, u64 f) { return a + b + c + d + e + f; }

u64 host_fp_pack(double a, double b) {
    u64 x = 0, y = 0;
    std::memcpy(&x, &a, sizeof x);
    std::memcpy(&y, &b, sizeof y);
    return x ^ y;
}

}  // namespace

#define CHECK(x)                                     \
    do {                                             \
        if (!(x)) {                                  \
            std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); \
            return 1;                                \
        }                                            \
    } while (0)

int main() {
    install_generic_foreign();

    // Six integer arguments; the result lands in rax and the guest return address is popped.
    u64 ret_slot = 0;
    Ctx c{};
    c.r[RSP] = (u64)&ret_slot;
    c.r[RDI] = 1, c.r[RSI] = 2, c.r[RDX] = 3, c.r[RCX] = 4, c.r[R8] = 5, c.r[R9] = 6;
    call_ind(&c, (u64)&host_sum);
    CHECK(c.r[RAX] == 21);
    CHECK(c.r[RSP] == (u64)&ret_slot + 8);

    // Floating-point arguments come from xmm0..7; an integer result still lands in rax.
    const double da = 1.5, db = 2.25;
    u64 wa = 0, wb = 0;
    std::memcpy(&wa, &da, sizeof wa);
    std::memcpy(&wb, &db, sizeof wb);
    u64 ret_slot2 = 0;
    Ctx d{};
    d.r[RSP] = (u64)&ret_slot2;
    d.x[0] = vscalar<u64>(wa);
    d.x[1] = vscalar<u64>(wb);
    call_ind(&d, (u64)&host_fp_pack);
    CHECK(d.r[RAX] == (wa ^ wb));
    CHECK(d.r[RSP] == (u64)&ret_slot2 + 8);

    std::puts("foreign: ok");
    return 0;
}
