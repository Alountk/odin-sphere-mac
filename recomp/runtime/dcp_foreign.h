// T10.c (odin-sphere-mac, GPL-2.0-or-later): the generic foreign call for recompiled code.
// The vendored dispatch hands every target that is neither a recompiled entry nor a registered
// host thunk to a ForeignHandler; this one calls it as the host service it is. Argument order is
// the guest's SysV x86-64 layout held in the Ctx: up to 6 integer args in rdi..r9 and 8 FP args
// in xmm0..7 (the arm64 host call places them in x0..x5 / v0..v7 the same way), result in rax.
// Known v1 gaps (spec L15): more than 6 integer arguments and floating-point results.
#pragma once

#include "dcp_rt.h"

namespace dcp::rt {

// Image base/size of the mapped eboot, so a bad target can be reported as an image offset.
void set_foreign_diagnostics(u64 image_base, u64 image_size);

// Installs the handler above with set_foreign_handler().
void install_generic_foreign();

}  // namespace dcp::rt
