// The render resolution of the translated game: the translator is told where the game holds its render size, and at run
// time a hook per site puts the chosen size there (see odd/tasks/translated-resolution.md).
#pragma once

#include <span>
#include <string>

#include "osl_resolution.h"

namespace osl {

// The `site` lines of a dcp_recompile patch list for these resolution sites: "site <hex offset> <hex bytes> skip", the
// bytes being the instruction as the game has it (the opcode, then the original constant). The translator refuses a
// build whose bytes differ, and the generated code skips the instruction where a host hook is installed.
std::string ResolutionSiteList(std::span<const OslResolutionSite> sites);

} // namespace osl
