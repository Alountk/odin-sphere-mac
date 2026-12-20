// The render resolution of the translated game: site hooks that do what the game's instructions would have done (see
// recomp_host.h). Apart from recomp_host.cpp so a test can link it with the runtime alone.
#include <array>
#include <cstdio>
#include <utility>

#include "dcp_dispatch.h"
#include "dcp_rt.h"
#include "recomp_host.h"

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
