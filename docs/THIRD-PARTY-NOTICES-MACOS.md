# Third-party components in the macOS bundle

This port is GPL-2.0-or-later (see the repository license). The app bundle also ships:

| Component | License | Source |
|---|---|---|
| Mesa / KosmicKrisp (Vulkan driver, built from tag `mesa-26.3.1`) | MIT | https://gitlab.freedesktop.org/mesa/mesa |
| Vulkan-Loader | Apache-2.0 | https://github.com/KhronosGroup/Vulkan-Loader |
| SDL3 | zlib | https://github.com/libsdl-org/SDL |
| FreeType | FreeType License (BSD-style) or GPL-2.0 | https://freetype.org |
| libpng | libpng License | http://www.libpng.org |
| xxHash | BSD-2-Clause | https://github.com/Cyan4973/xxHash |
| {fmt} | MIT | https://github.com/fmtlib/fmt |
| Zydis / Zycore | MIT | https://github.com/zyantific/zydis |
| OpenSSL | Apache-2.0 | https://www.openssl.org |
| SPIRV-Tools | Apache-2.0 | https://github.com/KhronosGroup/SPIRV-Tools |
| recomp (static recompiler, runs on the player's Mac) | MIT, from opencrown-mac (`recomp/LICENSE-NOTICE.md`) | this repository |

The shadPS4-derived renderer and the launcher come from saulob/odin-sphere-leifthrasir-pc
(GPL-2.0-or-later). No game data is included in this package, and no code translated from the game: the package
carries the recompiler (`Contents/Helpers/dcp_recompile`), and the player's Mac builds the translated game from their
own copy the first time they press Play.

The libraries are the unmodified Homebrew builds (or, for Mesa, an unmodified upstream tag),
copied into `Contents/Frameworks`. Each project's own license text applies.
