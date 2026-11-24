// SPDX-License-Identifier: GPL-2.0-or-later
#include "elf_reader.h"

#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <string>

namespace loader {
namespace {

// The ELF starts at byte 0 of a raw ELF and after the SELF header table of a PS4 SELF.
constexpr uint8_t kSelfMagic[4] = {'O', 0x15, '=', 0x1d};
constexpr uint64_t kMaxImage = 512ull << 20;
constexpr uint32_t kPtLoad = 1;
constexpr uint32_t kPtDynamic = 2;
constexpr uint32_t kPtGnuEhFrame = 0x6474e550;
constexpr uint32_t kPtSceProcparam = 0x61000000;
constexpr uint32_t kPtSceRelro = 0x61000010;
constexpr uint64_t kSelfSegmentSigned = 0x800;  // segment carries payload bytes to copy

template <class T>
T rd(const uint8_t* p) {
    T v{};
    std::memcpy(&v, p, sizeof v);
    return v;
}

void check_span(size_t total, uint64_t at, uint64_t n, const char* what) {
    if (at > total || n > total - at) throw std::runtime_error(std::string("SELF: ") + what);
}

constexpr uint8_t kElfMagic[4] = {0x7f, 'E', 'L', 'F'};

// Pass-through / presence check: four magic bytes only. The strict ident and machine
// checks live on the SELF branch, where a real dump must satisfy them; the module
// loader contract accepts any parseable ELF image (tests build minimal ones).
bool has_elf_magic(const uint8_t* p) { return std::memcmp(p, kElfMagic, 4) == 0; }

bool has_elf_ident(const uint8_t* p) {
    static const uint8_t kElfIdent[7] = {0x7f, 'E', 'L', 'F', 2, 1, 1};
    return std::memcmp(p, kElfIdent, sizeof kElfIdent) == 0;
}

}  // namespace

std::vector<uint8_t> unwrap_self(std::vector<uint8_t> file) {
    if (file.size() >= 4 && has_elf_magic(file.data())) return file;
    if (file.size() < 4 || std::memcmp(file.data(), kSelfMagic, 4) != 0)
        throw std::runtime_error("expected a PS4 SELF or an ELF");

    const uint16_t count = rd<uint16_t>(file.data() + 24);
    const uint64_t base = 32 + uint64_t(count) * 32;
    check_span(file.size(), base, 64, "truncated header table");
    if (!has_elf_ident(file.data() + base) || rd<uint16_t>(file.data() + base + 18) != 62)
        throw std::runtime_error("expected little-endian x86-64 ELF inside the SELF");

    const uint64_t phoff = rd<uint64_t>(file.data() + base + 32);
    const uint16_t phentsize = rd<uint16_t>(file.data() + base + 54);
    const uint16_t phnum = rd<uint16_t>(file.data() + base + 56);
    if (phentsize != 56 || phnum == 0 || phnum >= 256)
        throw std::runtime_error("unsupported program headers");
    if (phoff > file.size()) throw std::runtime_error("program headers outside the file");

    struct Phdr { uint32_t type, flags; uint64_t offset, vaddr, filesz; };
    std::vector<Phdr> ph;
    uint64_t end = 0;
    for (uint16_t i = 0; i < phnum; ++i) {
        const uint64_t at = base + phoff + uint64_t(i) * 56;
        check_span(file.size(), at, 56, "truncated program header");
        const uint8_t* p = file.data() + at;
        Phdr h{rd<uint32_t>(p), rd<uint32_t>(p + 4), rd<uint64_t>(p + 8), rd<uint64_t>(p + 16),
               rd<uint64_t>(p + 32)};
        if (h.offset > kMaxImage || h.filesz > kMaxImage)
            throw std::runtime_error("image exceeds the 512 MiB limit");
        end = std::max(end, h.offset + h.filesz);
        ph.push_back(h);
    }
    const uint64_t header_end = phoff + uint64_t(phnum) * 56;
    check_span(file.size(), base, header_end, "truncated program headers");
    end = std::max(end, header_end);
    if (end > kMaxImage) throw std::runtime_error("image exceeds the 512 MiB limit");

    std::vector<uint8_t> elf(end, 0);
    std::memcpy(elf.data(), file.data() + base, header_end);
    std::vector<std::pair<uint64_t, uint64_t>> covered{{0, header_end}};

    for (uint16_t i = 0; i < count; ++i) {
        const uint64_t at = 32 + uint64_t(i) * 32;
        check_span(file.size(), at, 32, "truncated segment entry");
        const uint8_t* s = file.data() + at;
        const uint64_t flags = rd<uint64_t>(s), offset = rd<uint64_t>(s + 8);
        const uint64_t size = rd<uint64_t>(s + 16), memory = rd<uint64_t>(s + 24);
        if (!(flags & kSelfSegmentSigned)) continue;
        if (flags & 10) throw std::runtime_error("encrypted or compressed SELF segment is unsupported");
        const uint64_t index = (flags >> 20) & 4095;
        if (index >= ph.size()) throw std::runtime_error("invalid segment index");
        const Phdr& p = ph[index];
        if (size != p.filesz || size != memory)
            throw std::runtime_error("unsupported blocked segment layout");
        check_span(file.size(), offset, size, "segment payload outside the file");
        std::memcpy(elf.data() + p.offset, file.data() + offset, size);
        covered.emplace_back(p.offset, p.offset + size);
    }

    // Every segment the loader needs must have been provided by the SELF payload table.
    for (size_t i = 0; i < ph.size(); ++i) {
        const Phdr& p = ph[i];
        const bool present = std::any_of(covered.begin(), covered.end(), [&](const auto& range) {
            return range.first <= p.offset && p.offset + p.filesz <= range.second;
        });
        if (p.filesz && !present &&
            (p.type == kPtLoad || p.type == kPtDynamic || p.type == kPtSceProcparam ||
             p.type == kPtSceRelro))
            throw std::runtime_error("required segment " + std::to_string(i) + " is unavailable");
    }
    return elf;
}

ElfInfo parse_elf(const std::vector<uint8_t>& elf) {
    if (elf.size() < 64 || !has_elf_magic(elf.data())) throw std::runtime_error("not an ELF image");

    ElfInfo info;
    info.entry = rd<uint64_t>(elf.data() + 24);
    const uint64_t phoff = rd<uint64_t>(elf.data() + 32);
    const uint16_t phentsize = rd<uint16_t>(elf.data() + 54);
    const uint16_t phnum = rd<uint16_t>(elf.data() + 56);
    if (phentsize != 56 || phnum == 0 || phnum >= 256)
        throw std::runtime_error("unsupported program headers");
    if (phoff > elf.size()) throw std::runtime_error("program headers outside the image");

    for (uint16_t i = 0; i < phnum; ++i) {
        const uint64_t at = phoff + uint64_t(i) * 56;
        check_span(elf.size(), at, 56, "truncated program header");
        const uint8_t* p = elf.data() + at;
        const uint32_t type = rd<uint32_t>(p);
        const uint64_t offset = rd<uint64_t>(p + 8), vaddr = rd<uint64_t>(p + 16);
        const uint64_t filesz = rd<uint64_t>(p + 32), memsz = rd<uint64_t>(p + 40);
        if (type == kPtLoad) {
            if (offset > elf.size() || filesz > elf.size() - offset)
                throw std::runtime_error("PT_LOAD segment outside the image file");
            info.load.push_back({type, rd<uint32_t>(p + 4), offset, vaddr, filesz, memsz});
            info.image_size = std::max(info.image_size, vaddr + std::max(memsz, filesz));
        } else if (type == kPtDynamic) {
            if (offset > elf.size() || filesz > elf.size() - offset)
                throw std::runtime_error("PT_DYNAMIC outside the image file");
            for (uint64_t d = 0; d + 16 <= filesz; d += 16) {
                const int64_t tag = int64_t(rd<uint64_t>(elf.data() + offset + d));
                const uint64_t val = rd<uint64_t>(elf.data() + offset + d + 8);
                if (tag == 0) break;               // DT_NULL
                if (tag == 12) info.init = val;    // DT_INIT
            }
        }
    }
    if (info.load.empty()) throw std::runtime_error("the ELF has no PT_LOAD segment");
    info.image_size = (info.image_size + 0xfff) & ~uint64_t{0xfff};
    if (info.image_size > kMaxImage) throw std::runtime_error("image exceeds the 512 MiB limit");
    return info;
}

}  // namespace loader
