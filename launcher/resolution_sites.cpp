#include "resolution_sites.h"

#include <cstdint>
#include <cstdio>

namespace osl {
namespace {

void AppendByte(std::string& out, unsigned value) {
    char two[3];
    std::snprintf(two, sizeof(two), "%02x", value & 0xffu);
    out += two;
}

void AppendWord(std::string& out, uint32_t value) {
    for (int shift = 0; shift < 32; shift += 8) AppendByte(out, value >> shift);
}

} // namespace

std::string ResolutionSiteList(std::span<const OslResolutionSite> sites) {
    std::string out;
    for (const OslResolutionSite& site : sites) {
        char offset[16];
        std::snprintf(offset, sizeof(offset), "%x", static_cast<unsigned>(site.offset));
        out += "site ";
        out += offset;
        out += ' ';
        for (unsigned i = 0; i < site.opcode_length; ++i) AppendByte(out, site.opcode[i]);
        AppendWord(out, site.value);
        if (site.packed_floats) AppendWord(out, site.value_high);
        out += " skip\n";
    }
    return out;
}

} // namespace osl
