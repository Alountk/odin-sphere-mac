// The health and experience hooks of the translated game, with the slots a translated library registers.
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "dcp_dispatch.h"
#include "dcp_rt.h"
#include "osl_cheats.h"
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

constexpr uint64_t kHealthAt = 0x5000, kExperienceAt = 0x6000, kGlobal = 0x100;

dcp::rt::SiteHook g_health_slot, g_experience_slot;

OslCheatHookSite Health() {
    OslCheatHookSite site{};
    site.kind = OSL_HOST_HOOK_HEALTH;
    site.at = kHealthAt;
    site.size = 3;
    site.player_global = kGlobal;
    return site;
}

OslCheatHookSite Experience() {
    OslCheatHookSite site{};
    site.kind = OSL_HOST_HOOK_EXPERIENCE;
    site.at = kExperienceAt;
    site.size = 3;
    return site;
}

void Register() {
    g_health_slot = nullptr;
    g_experience_slot = nullptr;
    dcp::rt::register_site_slot("eboot", kHealthAt, &g_health_slot);
    dcp::rt::register_site_slot("eboot", kExperienceAt, &g_experience_slot);
}

// The "game": the image with the player accessor's global, and the chain [[[global]+0xf8]+0x170] that ends in the player.
struct World {
    alignas(16) unsigned char image[0x200] = {};
    uint64_t root[0x40] = {};      // root + 0xf8 holds the HUD object
    uint64_t hud[0x40] = {};       // hud + 0x170 holds the player
    uint64_t player = 0x7a7a0000;  // an actor address; only compared
    World() {
        const uint64_t root_address = reinterpret_cast<uint64_t>(root);
        std::memcpy(image + kGlobal, &root_address, 8);
        root[0xf8 / 8] = reinterpret_cast<uint64_t>(hud);
        hud[0x170 / 8] = player;
    }
};

volatile uint8_t g_flags[OSL_CHEAT_COUNT + 1];

void TestHealth() {
    Register();
    World world;
    char error[200] = "";
    CHECK(recomp_install_cheat_hooks(nullptr, 0, world.image, g_flags, error, sizeof(error)));  // nothing to install is fine
    const OslCheatHookSite sites[] = {Health(), Experience()};
    CHECK(recomp_install_cheat_hooks(sites, 2, world.image, g_flags, error, sizeof(error)));
    CHECK(g_health_slot != nullptr && g_experience_slot != nullptr);

    dcp::rt::Ctx c{};
    const auto run = [&](int32_t delta, uint64_t actor) {
        c.r[dcp::rt::R14] = static_cast<uint32_t>(delta) | 0xffffffff00000000ull;  // only the low half counts
        c.r[dcp::rt::R12] = actor;
        return g_health_slot(&c);
    };
    for (volatile uint8_t &flag : g_flags) flag = 0;
    CHECK(run(-30, world.player) == 0);  // Off: the add runs
    g_flags[OSL_CHEAT_INFINITE_HEALTH] = 1;
    CHECK(run(-30, world.player) == 1);  // damage to the player: the add is skipped
    CHECK(run(-30, 0x1234) == 0);        // damage to an enemy: untouched
    CHECK(run(25, world.player) == 0);   // healing works
    CHECK(run(0, world.player) == 0);
    world.hud[0x170 / 8] = 0;
    CHECK(run(-30, world.player) == 0);  // no player on the HUD yet
    world.root[0xf8 / 8] = 0;
    CHECK(run(-30, world.player) == 0);  // no HUD yet
    uint64_t none = 0;
    std::memcpy(world.image + kGlobal, &none, 8);
    CHECK(run(-30, world.player) == 0);  // no root object yet
}

void TestExperience() {
    Register();
    World world;
    char error[200] = "";
    const OslCheatHookSite sites[] = {Health(), Experience()};
    CHECK(recomp_install_cheat_hooks(sites, 2, world.image, g_flags, error, sizeof(error)));
    dcp::rt::Ctx c{};
    const auto run = [&](uint32_t award, unsigned multiplier) {
        g_flags[OSL_CHEAT_COUNT] = static_cast<uint8_t>(multiplier);
        c.r[dcp::rt::RSI] = award | 0xdead00000000ull;  // the upper half is not the award
        const dcp::rt::u64 leave = g_experience_slot(&c);
        CHECK(leave == 0);  // never jumps: the two moves run next
        return c.r[dcp::rt::RSI];
    };
    CHECK(run(30, 0) == (30 | 0xdead00000000ull));  // Off: not touched at all
    CHECK(run(30, 100) == 3000);
    CHECK(run(30, 2) == 60 && run(30, 5) == 150 && run(30, 10) == 300);
    CHECK(run(100000, 100) == OSL_EXPERIENCE_CAP);  // capped at what the last level needs
    CHECK(run(OSL_EXPERIENCE_CAP, 2) == OSL_EXPERIENCE_CAP);
    CHECK(run(0, 100) == 0);
}

void TestInstallRefused() {
    Register();
    World world;
    char error[200] = "";
    OslCheatHookSite missing = Experience();
    missing.at = 0x7000;  // no slot there
    const OslCheatHookSite sites[] = {Health(), missing};
    CHECK(!recomp_install_cheat_hooks(sites, 2, world.image, g_flags, error, sizeof(error)));
    CHECK(std::strstr(error, "0x7000") != nullptr);
    CHECK(g_health_slot == nullptr && g_experience_slot == nullptr);  // the one before it is taken back
}

}  // namespace

int main() {
    TestHealth();
    TestExperience();
    TestInstallRefused();
    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
