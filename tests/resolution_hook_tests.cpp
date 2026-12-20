// recomp_apply_resolution against the recompiler runtime, with the hook slots a translated library registers.
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "dcp_dispatch.h"
#include "dcp_rt.h"
#include "osl_resolution.h"
#include "recomp_host.h"

namespace {

int g_checks = 0, g_failures = 0;
#define CHECK(cond)                                                                   \
    do {                                                                              \
        ++g_checks;                                                                   \
        if (!(cond)) {                                                                \
            ++g_failures;                                                             \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);               \
        }                                                                             \
    } while (0)

const OslResolutionSite kSites[] = {
    {0x1000, 1, {0xbe}, 1920, 0, 0, 0, 0},                                    // mov esi, width
    {0x1010, 2, {0x41, 0xb8}, 1080, 1, 0, 0, 0},                              // mov r8d, height
    {0x1020, 2, {0x48, 0xb8}, 0x44f00000, 0, 0x44870000, 1, 0},               // movabs rax, floats
    {0x1030, 7, {0xc7, 0x84, 0x24, 0xf8, 0x00, 0x00, 0x00}, 0x4000000, 0, 0, 0, 1}, // mov [rsp+0xf8], budget
};
constexpr size_t kCount = sizeof(kSites) / sizeof(kSites[0]);

// One slot per site, registered by name and offset as the generated table does.
dcp::rt::SiteHook g_slots[kCount];

void register_slots(size_t count) {
    for (size_t i = 0; i < count; ++i) dcp::rt::register_site_slot("eboot", kSites[i].offset, &g_slots[i]);
}

dcp::rt::u64 run(size_t index, dcp::rt::Ctx& c) { return g_slots[index] ? g_slots[index](&c) : 0; }

void TestAppliesEverySite() {
    register_slots(kCount);
    const OslResolution target = osl_render_target(&osl_resolutions[5], &osl_aspect_ratios[0]);
    char error[320] = "";
    CHECK(recomp_apply_resolution(kSites, kCount, &target, error, sizeof(error)));
    for (size_t i = 0; i < kCount; ++i) CHECK(g_slots[i] != nullptr);

    dcp::rt::Ctx c{};
    unsigned char stack[0x200] = {};
    c.r[dcp::rt::RSP] = reinterpret_cast<uint64_t>(stack) + 0x10;
    c.r[dcp::rt::RSI] = ~0ull;
    CHECK(run(0, c) != 0);  // non-zero: the generated code skips the original instruction
    CHECK(c.r[dcp::rt::RSI] == static_cast<uint64_t>(target.width));
    CHECK(run(1, c) != 0);
    CHECK(c.r[dcp::rt::R8] == static_cast<uint64_t>(target.height));
    CHECK(run(2, c) != 0);
    const float width = static_cast<float>(target.width), height = static_cast<float>(target.height);
    uint32_t low = 0, high = 0;
    std::memcpy(&low, &width, 4);
    std::memcpy(&high, &height, 4);
    CHECK(c.r[dcp::rt::RAX] == (static_cast<uint64_t>(high) << 32 | low));
    CHECK(run(3, c) != 0);
    uint32_t budget = 0;
    std::memcpy(&budget, stack + 0x10 + 0xf8, 4);
    CHECK(budget == osl_scaled_budget(0x4000000, &target));
}

// Each site has its own hook: the 3840 and the 2160 do not end up in each other's registers.
void TestSitesAreIndependent() {
    const OslResolution target = osl_render_target(&osl_resolutions[3], &osl_aspect_ratios[0]);
    char error[320] = "";
    CHECK(recomp_apply_resolution(kSites, 2, &target, error, sizeof(error)));
    dcp::rt::Ctx c{};
    run(1, c);
    CHECK(c.r[dcp::rt::R8] == static_cast<uint64_t>(target.height) && c.r[dcp::rt::RSI] == 0);
}

void TestMissingSlotInstallsNothing() {
    const OslResolutionSite extra[] = {kSites[0], kSites[1], {0x2000, 1, {0xba}, 1080, 1, 0, 0, 0}};  // 0x2000 has no slot
    for (dcp::rt::SiteHook& slot : g_slots) slot = nullptr;
    const OslResolution target = osl_render_target(&osl_resolutions[5], &osl_aspect_ratios[0]);
    char error[320] = "";
    CHECK(!recomp_apply_resolution(extra, 3, &target, error, sizeof(error)));
    CHECK(std::strstr(error, "has no hook") && std::strstr(error, "0x2000"));
    CHECK(g_slots[0] == nullptr && g_slots[1] == nullptr);  // the ones installed before it are taken back
}

void TestUnknownInstructionInstallsNothing() {
    const OslResolutionSite odd[] = {kSites[0], {0x1040, 2, {0x0f, 0xb8}, 1920, 0, 0, 0, 0}};
    for (dcp::rt::SiteHook& slot : g_slots) slot = nullptr;
    const OslResolution target = osl_render_target(&osl_resolutions[5], &osl_aspect_ratios[0]);
    char error[320] = "";
    CHECK(!recomp_apply_resolution(odd, 2, &target, error, sizeof(error)));
    CHECK(std::strstr(error, "0x1040"));
    CHECK(g_slots[0] == nullptr);
}

void TestTooManySites() {
    static OslResolutionSite many[33];
    for (OslResolutionSite& site : many) site = kSites[0];
    const OslResolution target = osl_render_target(&osl_resolutions[5], &osl_aspect_ratios[0]);
    char error[320] = "";
    CHECK(!recomp_apply_resolution(many, 33, &target, error, sizeof(error)));
    CHECK(std::strstr(error, "too many"));
}

}  // namespace

int main() {
    TestAppliesEverySite();
    TestSitesAreIndependent();
    TestMissingSlotInstallsNothing();
    TestUnknownInstructionInstallsNothing();
    TestTooManySites();
    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
