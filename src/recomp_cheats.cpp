// Infinite Health and the Experience Multiplier in the translated game: host hooks at the sites the translator left (see
// osl_cheats.h OslCheatHookSite and recomp_host.h). They do what the x86 stubs' changed code did.
#include <cstdio>
#include <cstring>

#include "dcp_dispatch.h"
#include "dcp_rt.h"
#include "recomp_host.h"

namespace {

volatile uint8_t *g_flags = nullptr;       // OSL_CHEAT_COUNT switch bytes, then the Experience Multiplier's
const unsigned char *g_image = nullptr;    // where the eboot is mapped
uint64_t g_player_global = 0;              // image offset of the player accessor's global (0: none)

dcp::rt::u64 read64(dcp::rt::u64 address) {
    dcp::rt::u64 value = 0;
    std::memcpy(&value, reinterpret_cast<const void *>(address), sizeof(value));
    return value;
}

// Before `add r13d,r14d` of the shared HP change (actor in r12, delta in r14d): skip the add when the delta is negative
// and the actor is the player the HUD shows, [[[global]+0xf8]+0x170], read the way the game's player accessor reads it.
dcp::rt::u64 health_hook(dcp::rt::Ctx *c) {
    if (!g_flags[OSL_CHEAT_INFINITE_HEALTH] || static_cast<int32_t>(c->r[dcp::rt::R14]) >= 0 || !g_player_global) return 0;
    dcp::rt::u64 object = read64(reinterpret_cast<dcp::rt::u64>(g_image) + g_player_global);
    if (!object) return 0;
    object = read64(object + 0xf8);
    if (!object) return 0;
    object = read64(object + 0x170);
    return object == c->r[dcp::rt::R12] ? 1 : 0;  // 1: the add is skipped
}

// Before `mov rbx,rdi` at the start of the award function (character in rdi, award in esi): the award times the switch
// byte, capped at what the last level needs. The switch byte is the multiplier, 0 for Off.
dcp::rt::u64 experience_hook(dcp::rt::Ctx *c) {
    const unsigned multiplier = g_flags[OSL_CHEAT_COUNT];
    if (!multiplier) return 0;
    dcp::rt::u64 award = static_cast<uint32_t>(c->r[dcp::rt::RSI]) * static_cast<dcp::rt::u64>(multiplier);
    if (award > OSL_EXPERIENCE_CAP) award = OSL_EXPERIENCE_CAP;
    c->r[dcp::rt::RSI] = award;  // a 32-bit write: the upper half is zero
    return 0;
}

}  // namespace

extern "C" int recomp_install_cheat_hooks(const OslCheatHookSite *sites, size_t count, const unsigned char *image,
                                          volatile uint8_t *flags, char *error, size_t error_size) {
    size_t installed = 0;
    for (; installed < count; ++installed) {
        const OslCheatHookSite &site = sites[installed];
        const dcp::rt::SiteHook hook = site.kind == OSL_HOST_HOOK_HEALTH ? health_hook : experience_hook;
        if (!dcp::rt::set_site_hook("eboot", site.at, hook)) break;
    }
    if (installed < count) {
        const uint64_t at = sites[installed].at;
        for (size_t i = 0; i < installed; ++i) dcp::rt::set_site_hook("eboot", sites[i].at, nullptr);
        std::snprintf(error, error_size, "cheats: the translated game has no hook at image offset 0x%llx",
                      static_cast<unsigned long long>(at));
        return 0;
    }
    g_flags = flags;
    g_image = image;
    g_player_global = 0;
    for (size_t i = 0; i < count; ++i)
        if (sites[i].kind == OSL_HOST_HOOK_HEALTH) g_player_global = sites[i].player_global;
    return 1;
}
