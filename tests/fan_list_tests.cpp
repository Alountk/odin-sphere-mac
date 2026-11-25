// Triangle fans are rewritten as 32-bit triangle lists where the driver would otherwise unroll them with compute
// (KosmicKrisp: Metal has no fans), keeping each triangle's winding and provoking vertex.
#include <cstdint>
#include <cstdio>
#include <vector>

#include "video_core/renderer_vulkan/vk_fan_list.h"

namespace {
int checks, failures;
void Check(bool ok, const char* name) {
    ++checks;
    if (!ok) {
        ++failures;
        std::printf("FAIL: %s\n", name);
    }
}

using List = std::vector<std::uint32_t>;

template <typename T>
List Convert(const std::vector<T>& fan, bool restart, bool provoking_last) {
    List out(Vulkan::FanListCapacity(std::uint32_t(fan.size())), 0xDEAD);
    const std::uint32_t written = Vulkan::FanToList<T>(
        fan.data(), std::uint32_t(fan.size()), restart, provoking_last, out.data());
    Check(written <= out.size(), "output fits the capacity");
    out.resize(written);
    return out;
}
} // namespace

int main() {
    using u16 = std::uint16_t;
    using u32 = std::uint32_t;
    // Vulkan numbers fan triangle i as (v[i+1], v[i+2], v[0]), the first one provoking.
    Check(Convert<u16>({10, 11, 12, 13}, false, false) == List{11, 12, 10, 12, 13, 10},
          "quad fan, first vertex provoking");
    // With the last vertex provoking, v[i+2] must end the triangle.
    Check(Convert<u16>({10, 11, 12, 13}, false, true) == List{10, 11, 12, 10, 12, 13},
          "quad fan, last vertex provoking");
    Check(Convert<u32>({100000, 1, 2}, false, false) == List{1, 2, 100000}, "32-bit indices");
    Check(Convert<u16>({1, 2}, false, false).empty(), "two indices draw nothing");
    Check(Convert<u16>({}, false, false).empty(), "no indices draw nothing");
    Check(Convert<u16>({0, 1, 0xFFFF}, false, false) == List{1, 0xFFFF, 0},
          "0xFFFF is a plain index without restart");
    Check(Convert<u16>({0, 1, 2, 0xFFFF, 5, 6, 7, 8}, true, false) ==
              List{1, 2, 0, 6, 7, 5, 7, 8, 5},
          "restart begins a new fan");
    Check(Convert<u32>({0, 1, 0xFFFFFFFF, 0xFFFFFFFF, 3, 4, 5}, true, false) == List{4, 5, 3},
          "short and empty fans between restarts draw nothing");
    Check(Convert<u32>({0, 1, 0xFFFF}, true, false) == List{1, 0xFFFF, 0},
          "the 32-bit restart index is 0xFFFFFFFF");
    // A non-indexed fan is the sequence 0..n-1.
    List sequence(Vulkan::FanListCapacity(5));
    sequence.resize(Vulkan::FanSequenceToList(5, false, sequence.data()));
    Check(sequence == List{1, 2, 0, 2, 3, 0, 3, 4, 0}, "non-indexed fan");
    Check(Vulkan::FanSequenceToList(2, false, sequence.data()) == 0, "short non-indexed fan");
    std::printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
