// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

// osl: Metal has no triangle fans, so KosmicKrisp unrolls every fan with compute, which ends the
// render pass around each draw. The renderer rewrites fans as triangle lists instead. The output is
// 32-bit on purpose: the driver also unrolls index buffers that are misaligned or over-read.
#include <cstdint>

namespace Vulkan {

/// Whether fans are drawn as lists: only on macOS, whose driver would unroll them.
#ifdef __APPLE__
inline constexpr bool FansDrawnAsLists = true;
#else
inline constexpr bool FansDrawnAsLists = false;
#endif

/// Most list indices a fan of `count` indices can need (restarts only lower it).
constexpr std::uint32_t FanListCapacity(std::uint32_t count) {
    return count < 3 ? 0 : (count - 2) * 3;
}

namespace FanDetail {
// Vulkan's fan triangle i is (v[i+1], v[i+2], v[0]), first vertex provoking. With the last vertex
// provoking, v[i+2] has to come last: (v[0], v[i+1], v[i+2]) is the same winding.
inline std::uint32_t* Triangle(std::uint32_t* out, std::uint32_t hub, std::uint32_t a,
                               std::uint32_t b, bool provoking_last) {
    *out++ = provoking_last ? hub : a;
    *out++ = provoking_last ? a : b;
    *out++ = provoking_last ? b : hub;
    return out;
}
} // namespace FanDetail

/// Writes the triangle list of an indexed fan into `out` (FanListCapacity(count) entries) and
/// returns the number written. With `restart`, the all-ones index of T starts a new fan.
template <typename T>
std::uint32_t FanToList(const T* fan, std::uint32_t count, bool restart, bool provoking_last,
                        std::uint32_t* out) {
    const std::uint32_t* const start = out;
    std::uint32_t hub = 0, previous = 0, length = 0;
    for (std::uint32_t i = 0; i < count; ++i) {
        if (restart && fan[i] == static_cast<T>(~T{})) {
            length = 0;
            continue;
        }
        const std::uint32_t index = fan[i];
        if (length == 0) {
            hub = index;
        } else if (length >= 2) {
            out = FanDetail::Triangle(out, hub, previous, index, provoking_last);
        }
        previous = index;
        ++length;
    }
    return static_cast<std::uint32_t>(out - start);
}

/// The same for a non-indexed fan, as indices 0..count-1.
inline std::uint32_t FanSequenceToList(std::uint32_t count, bool provoking_last,
                                       std::uint32_t* out) {
    const std::uint32_t* const start = out;
    for (std::uint32_t i = 2; i < count; ++i) {
        out = FanDetail::Triangle(out, 0, i - 1, i, provoking_last);
    }
    return static_cast<std::uint32_t>(out - start);
}

} // namespace Vulkan
