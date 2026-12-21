// A plaintext PS4 SELF built in memory, for the tests that need an executable to map.
#pragma once

#include <cstdint>
#include <cstring>
#include <vector>

namespace self_image {

using Bytes = std::vector<uint8_t>;

template <typename T> void Put(Bytes& out, size_t at, T value) {
    if (out.size() < at + sizeof(T)) {
        out.resize(at + sizeof(T));
    }
    std::memcpy(out.data() + at, &value, sizeof(T));
}

struct Segment {
    uint32_t type = 1, flags = 5;
    uint64_t vaddr = 0, memsz = 0;
    Bytes data;
};

// A plaintext PS4 SELF holding `segments`, each stored whole, as the boot image reads them.
Bytes MakeSelf(const std::vector<Segment>& segments, uint64_t entry = 0x40) {
    const uint16_t count = static_cast<uint16_t>(segments.size());
    const uint64_t base = 32 + uint64_t{count} * 32;
    const uint64_t headers = base + 64;
    uint64_t data_at = (headers + 56 * segments.size() + 15) & ~uint64_t{15};
    Bytes file(data_at, 0);
    const uint8_t magic[4] = {'O', 0x15, '=', 0x1d};
    std::memcpy(file.data(), magic, 4);
    file[4] = 0;
    file[5] = 1;
    file[6] = 1;
    file[7] = 0x12;
    Put<uint16_t>(file, 12, static_cast<uint16_t>(base));
    Put<uint16_t>(file, 24, count);
    const uint8_t ident[7] = {0x7f, 'E', 'L', 'F', 2, 1, 1};
    std::memcpy(file.data() + base, ident, sizeof(ident));
    Put<uint16_t>(file, base + 16, 0xfe10);
    Put<uint16_t>(file, base + 18, 62);
    Put<uint64_t>(file, base + 24, entry);
    Put<uint64_t>(file, base + 32, 64);
    Put<uint16_t>(file, base + 54, 56);
    Put<uint16_t>(file, base + 56, count);
    for (size_t i = 0; i < segments.size(); ++i) {
        const Segment& s = segments[i];
        const uint64_t ph = headers + i * 56;
        Put<uint32_t>(file, ph, s.type);
        Put<uint32_t>(file, ph + 4, s.flags);
        Put<uint64_t>(file, ph + 8, data_at);
        Put<uint64_t>(file, ph + 16, s.vaddr);
        Put<uint64_t>(file, ph + 32, s.data.size());
        Put<uint64_t>(file, ph + 40, s.memsz);
        Put<uint64_t>(file, ph + 48, 0x4000);
        const uint64_t entry_at = 32 + i * 32;
        Put<uint64_t>(file, entry_at, 0x800 | (uint64_t{i} << 20));
        Put<uint64_t>(file, entry_at + 8, data_at);
        Put<uint64_t>(file, entry_at + 16, s.data.size());
        Put<uint64_t>(file, entry_at + 24, s.data.size());
        file.resize(data_at + s.data.size());
        std::memcpy(file.data() + data_at, s.data.data(), s.data.size());
        data_at = (data_at + s.data.size() + 15) & ~uint64_t{15};
        file.resize(data_at, 0);
    }
    Put<uint64_t>(file, 16, file.size());
    return file;
}

} // namespace self_image
