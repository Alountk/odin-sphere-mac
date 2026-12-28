// The title menu Exit Game hooks of the translated game, with the slots a translated library registers.
#include <cstdint>
#include <cstdio>

#include "dcp_dispatch.h"
#include "dcp_rt.h"
#include "osl_title_menu_exit.h"
#include "recomp_host.h"

namespace {

int g_checks = 0, g_failures = 0;
#define CHECK(cond)                                                    \
    do {                                                               \
        ++g_checks;                                                    \
        if (!(cond)) {                                                 \
            ++g_failures;                                              \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                              \
    } while (0)

dcp::rt::SiteHook g_slots[OSL_TITLE_EXIT_HOOKS];
unsigned char g_patch_slot;
int g_exits = 0;
void CountExit() { ++g_exits; }

OslTitleExitTranslated Plan(uint64_t base) {
    OslTitleExitTranslated plan{};
    plan.byte_count = 1;
    plan.bytes[0].at = base + 0x10;
    plan.hook_count = OSL_TITLE_EXIT_HOOKS;
    for (int kind = 0; kind < OSL_TITLE_EXIT_HOOKS; ++kind) {
        plan.hooks[kind].at = base + 0x100 + 0x10u * kind;
        for (int row = 0; row < 4; ++row) plan.hooks[kind].rows[row] = 100 * kind + row;
    }
    return plan;
}

void Register(uint64_t base, int hooks) {
    for (dcp::rt::SiteHook &slot : g_slots) slot = nullptr;
    g_patch_slot = 0;
    dcp::rt::register_patch_slot("eboot", base + 0x10, &g_patch_slot);
    for (int kind = 0; kind < hooks; ++kind) dcp::rt::register_site_slot("eboot", base + 0x100 + 0x10u * kind, &g_slots[kind]);
}

void TestMissingSite() {
    Register(0x10000, OSL_TITLE_EXIT_HOOKS - 1);
    const OslTitleExitTranslated plan = Plan(0x10000);
    char error[200] = "";
    CHECK(!recomp_install_title_exit(&plan, error, sizeof(error)));
    CHECK(error[0] != 0 && g_patch_slot == 0);
    for (const dcp::rt::SiteHook slot : g_slots) CHECK(slot == nullptr);
}

void TestHooks() {
    Register(0x20000, OSL_TITLE_EXIT_HOOKS);
    const OslTitleExitTranslated plan = Plan(0x20000);
    char error[200] = "";
    osl_title_menu_exit_set_host(CountExit);
    CHECK(recomp_install_title_exit(&plan, error, sizeof(error)));
    CHECK(g_patch_slot == 1);
    for (const dcp::rt::SiteHook slot : g_slots) CHECK(slot != nullptr);
    if (g_failures) return;

    dcp::rt::Ctx c{};
    const auto run = [&](int kind, uint64_t rax) {
        c.r[dcp::rt::RAX] = rax;
        return g_slots[kind](&c);
    };
    osl_title_menu_exit_rearm();
    CHECK(run(OSL_TITLE_EXIT_REFINED_RESULT, 2) == 0 && g_exits == 0);
    CHECK(run(OSL_TITLE_EXIT_REFINED_RESULT, 4) == 0 && g_exits == 1);  // the EXIT row

    // MODE takes the result path with the value 4, which must not count as the EXIT row.
    osl_title_menu_exit_rearm();
    CHECK(run(OSL_TITLE_EXIT_REFINED_MODE, 0) == 1 && c.r[dcp::rt::RAX] == 4);
    CHECK(run(OSL_TITLE_EXIT_REFINED_RESULT, 4) == 0 && g_exits == 1);
    CHECK(run(OSL_TITLE_EXIT_REFINED_RESULT, 4) == 0 && g_exits == 2);

    osl_title_menu_exit_rearm();
    CHECK(run(OSL_TITLE_EXIT_CLASSIC_CONFIRM, 2) == 0 && g_exits == 2);
    CHECK(run(OSL_TITLE_EXIT_CLASSIC_CONFIRM, 3) == 0 && g_exits == 3);

    CHECK(run(OSL_TITLE_EXIT_CLASSIC_ROW_A, 3) == 1 && c.r[dcp::rt::RSI] == 100u * OSL_TITLE_EXIT_CLASSIC_ROW_A + 3);
    CHECK(run(OSL_TITLE_EXIT_CLASSIC_ROW_B, 1) == 1 && c.r[dcp::rt::R14] == 100u * OSL_TITLE_EXIT_CLASSIC_ROW_B + 1);
    CHECK(run(OSL_TITLE_EXIT_CLASSIC_ROW_C, 2) == 1 && c.r[dcp::rt::RSI] == 100u * OSL_TITLE_EXIT_CLASSIC_ROW_C + 2);
    CHECK(run(OSL_TITLE_EXIT_CLASSIC_ROW_C, 9) == 0);  // out of the table: the game's own load runs
}

}  // namespace

int main() {
    TestMissingSite();
    TestHooks();
    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
