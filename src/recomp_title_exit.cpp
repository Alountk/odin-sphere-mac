// Title menu Exit Game in the translated game: the site hooks do what the x86 stubs of title_menu_exit.c did.
#include <cstdio>
#include <cstring>

#include "dcp_dispatch.h"
#include "dcp_rt.h"
#include "recomp_host.h"

namespace {

int32_t g_rows[3][4];          // the Classic lookups, A to C
bool g_mode_selected = false;  // the MODE row is on its way to the result store (menu thread only)

dcp::rt::u64 refined_result_hook(dcp::rt::Ctx *c) {
    if (g_mode_selected) g_mode_selected = false;  // MODE's value equals the EXIT row's number
    else if (static_cast<uint32_t>(c->r[dcp::rt::RAX]) == 4) osl_title_menu_exit_request();
    return 0;
}

dcp::rt::u64 refined_mode_hook(dcp::rt::Ctx *c) {
    g_mode_selected = true;
    c->r[dcp::rt::RAX] = 4;  // the value the game expects for MODE; leave for the result store
    return 1;
}

dcp::rt::u64 classic_confirm_hook(dcp::rt::Ctx *c) {
    if (static_cast<uint32_t>(c->r[dcp::rt::RAX]) == 3) osl_title_menu_exit_request();
    return 0;
}

// In place of the table load: the row is in rax, and the four-row table gives the value.
template <int Table, int Register>
dcp::rt::u64 classic_row_hook(dcp::rt::Ctx *c) {
    const dcp::rt::u64 row = c->r[dcp::rt::RAX];
    if (row > 3) return 0;
    c->r[Register] = static_cast<uint32_t>(g_rows[Table][row]);  // a 32-bit write: the upper half is zero
    return 1;
}

}  // namespace

extern "C" int recomp_install_title_exit(const OslTitleExitTranslated *plan, char *error, size_t error_size) {
    static const dcp::rt::SiteHook hooks[OSL_TITLE_EXIT_HOOKS] = {
        &refined_result_hook,
        &refined_mode_hook,
        &classic_confirm_hook,
        &classic_row_hook<0, dcp::rt::RSI>,
        &classic_row_hook<1, dcp::rt::R14>,
        &classic_row_hook<2, dcp::rt::RSI>,
    };
    for (int t = 0; t < 3; ++t) std::memcpy(g_rows[t], plan->hooks[OSL_TITLE_EXIT_CLASSIC_ROW_A + t].rows, sizeof(g_rows[t]));
    size_t installed = 0, patched = 0;
    for (; installed < OSL_TITLE_EXIT_HOOKS; ++installed)
        if (!dcp::rt::set_site_hook("eboot", plan->hooks[installed].at, hooks[installed])) break;
    if (installed == OSL_TITLE_EXIT_HOOKS)
        for (; patched < plan->byte_count; ++patched)
            if (!dcp::rt::set_patch("eboot", plan->bytes[patched].at, true)) break;
    if (installed == OSL_TITLE_EXIT_HOOKS && patched == plan->byte_count) return 1;

    const uint64_t missing = installed < OSL_TITLE_EXIT_HOOKS ? plan->hooks[installed].at : plan->bytes[patched].at;
    for (size_t i = 0; i < installed; ++i) dcp::rt::set_site_hook("eboot", plan->hooks[i].at, nullptr);
    for (size_t i = 0; i < patched; ++i) dcp::rt::set_patch("eboot", plan->bytes[i].at, false);
    std::snprintf(error, error_size, "the translated game has no site at image offset 0x%llx",
                  static_cast<unsigned long long>(missing));
    return 0;
}
