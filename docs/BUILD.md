# Building odin-sphere-mac

Primary target: **macOS arm64 (Apple Silicon)** (decision D6 in `odd/tasks/odin-sphere-mac.md`).
The x86_64/Rosetta build is an optional differential-test oracle, not the product.

## Prerequisites

- macOS with Xcode Command Line Tools (developed on macOS 27.2.1 / AppleClang 21)
- Homebrew (arm64, `/opt/homebrew`)
- Brew packages: `sdl3` `vulkan-headers` `vulkan-loader` `molten-vk` `glslang` `boost`
  `fmt` `zydis` `robin-map` `freetype` `libpng` `zlib` `openssl@3` `xxhash`
- VMA single header at `/usr/local/include/vk_mem_alloc.h` (sha256-pinned upstream convention)
- Pinned sources fetched by `tools/build.sh` from `gpu/deps.txt` (imgui, magic_enum, miniz,
  xbyak, trg-launcher) — fetched, never committed

## Build

```sh
./tools/build-macos.sh            # OSL_ARCH=arm64 by default
```

Output: `build/cmake/macos-arm64/bin/odin_sphere_leifthrasir` — Mach-O arm64 (the script
verifies the architecture after linking).

`OSL_ARCH=x86_64 ./tools/build-macos.sh` configures the legacy oracle tree; it compiles the
sources but cannot link against arm64-only Homebrew dylibs (known, accepted under D6).

## Tests

```sh
cd build/cmake/macos-arm64
ninja osl-tests osl-log-tests osl-isa-tests osl-tiling-tests
./bin/osl-tests && ./bin/osl-log-tests && ./bin/osl-isa-tests && ./bin/osl-tiling-tests
```

On arm64 the CPUID host-probe cases in `osl-isa-tests` print `skipped: CPUID is x86-only`;
all decode/emulation, log, tiling and feature-parity checks run normally.

## Known issues (arm64, T5 items)

- `enter_on_stack` and `osl_fiber_switch`/`osl_fiber_start` are fail-fast stubs: their arm64
  implementations belong to T5 (guest entry + fibers), with T10 providing the recompiled guest.
- The legacy `build/cmake/macos-x86_64` tree does not compile `vk_frame_capture.cpp`
  (`std::to_chars` availability: macOS 13.3) — pre-existing config drift in the stale tree,
  untouched by the arm64 work; relevant only if the optional oracle is ever revived.
