// PS4 SELF->ELF and ELF readers for the recompiler's module loader.
// SPDX-License-Identifier: GPL-2.0-or-later
// Written for odin-sphere-mac; the SELF/ELF format contract follows launcher/boot_image.cpp
// (ParseSelf) in this repository. The rest of recomp/ is MIT (opencrown-mac NOTICE.md:13).
#pragma once

#include <cstdint>
#include <vector>

namespace loader {

struct ElfSegment {
    uint32_t type = 0;
    uint32_t flags = 0;
    uint64_t offset = 0;
    uint64_t vaddr = 0;
    uint64_t filesz = 0;
    uint64_t memsz = 0;
};

struct ElfInfo {
    uint64_t entry = 0;
    uint64_t init = 0;
    uint64_t image_size = 0;
    std::vector<ElfSegment> load;
};

// A plaintext PS4 SELF (fake-signed or decrypted dump) back to its ELF image; a raw ELF
// passes through unchanged. Throws std::runtime_error on anything else.
std::vector<uint8_t> unwrap_self(std::vector<uint8_t> file);

// Parse a little-endian x86-64 ELF image: PT_LOAD segments, entry, DT_INIT, image extent.
// The image is laid out at base 0 (same contract as opencrown's module loader).
ElfInfo parse_elf(const std::vector<uint8_t>& elf);

}  // namespace loader
