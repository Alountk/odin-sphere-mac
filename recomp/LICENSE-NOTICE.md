# recomp/ licence notice

This directory is the static recompiler adapted for Odin Sphere Leifthrasir (PS4).

## Vendored, MIT

The decoder, CFG discovery, lifter, dispatch runtime, tools and tests were copied
verbatim from `opencrown-mac` `linux-port/recomp/`, which `opencrown-mac/docs/NOTICE.md:13`
lists among that fork's own MIT-licensed additions:

> - `linux-port/recomp/` (the static recompiler and its runtime and tests)

Nothing else from opencrown-mac is used here: in particular
`linux-port/src/loader/` (Nezara's work, not MIT) was **not** copied.
Provenance: opencrown-mac commit recorded in this repository's spec log (L12).

## Written for this repository, GPL-2.0-or-later

- `tools/elf_reader.h`, `tools/elf_reader.cpp` — the PS4 SELF->ELF and ELF readers.
  The format contract follows `launcher/boot_image.cpp` (`ParseSelf`) in this
  repository, whose licence is GPL-2.0-or-later. These files replace the
  `loader/elf.h` dependency of the original tools.
- `CMakeLists.txt` — standalone build for this repository.

The repository as a whole is GPL-2.0-or-later (see `/LICENSE`); also authored here under
GPL-2.0-or-later are `tests/test_foreign.cpp` and `runtime/dcp_foreign.{h,cpp}`;
`src/recomp_host.{h,cpp}` in the main source tree is likewise GPL-2.0-or-later.

## Third-party (fetched at configure time)

Zydis v4.1.0 (MIT) is fetched by CMake `FetchContent` and is not vendored in this tree.
