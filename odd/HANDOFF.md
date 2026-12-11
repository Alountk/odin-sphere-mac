# HANDOFF — odin-sphere-mac (resume state for ANY CLI/session)

> One-screen resume document. Read this first, then the relevant task specs in
> `odd/tasks/` (`odin-sphere-mac.md`, `on-device-build.md`, `europe-edition.md`).
> Last updated: 2026-12-11 (on `main`, `v0.3.2` + PR #10).

## Goal

Port **Odin Sphere Leifthrasir (PS4)** to **macOS native arm64** (Apple Silicon, macOS 26+ / Metal 4),
as a fork of `saulob/odin-sphere-leifthrasir-pc` v0.3.0 (GPL-2.0-or-later, HLE loader running
statically recompiled x86-64 → arm64 code + shadPS4-derived Vulkan renderer over KosmicKrisp).

## Non-negotiable rules

- **Game files**: `CUSA05083/**` (and any user `.pkg` / installed game data) are gitignored, never
  committed/pushed, never read except via **user-authorized tool runs**; only aggregate results
  reach the conversation.
- **No translated game code in distributed builds**: `OSL_GAME_DYLIB` builds ship `dcp_recompile` +
  runtime headers (`package-macos.sh` runs `tools/check-bundle-no-game-code.sh` and aborts if any
  translated symbol or shard is found).
- **License**: GPL-2.0-or-later (`LICENSE`). Vendored `recomp/` from `opencrown-mac` is MIT
  (`recomp/LICENSE-NOTICE.md`). OpenCrown loader/HLE/renderer code is NOT reusable.
- **Process**: step by step — one phase at a time, verified, with the user's go-ahead.
  Reply language: **Spanish**.
- **No `git push` / no branch merge without the user asking.**
- **Subagent edit surfaces**: never `gpu/third_party/**`, `third_party/**`, `CUSA05083/**`;
  never weaken warnings (no new `-Wno-*`), never remove sources/targets, no commit/add/push
  from subagents.
- **Notarization**: permanently out of scope (free project); ad-hoc signature only (`docs/MACOS.md`).

## Current state (2026-12-11)

- Repo: `https://github.com/Alountk/odin-sphere-mac` (private), workspace
  `/Volumes/Mac_Nvme/Dev/rea/projects/odin-sphere-mac`, branch `main` at `864fc73` (PR #10, after
  `v0.3.2` tag `99685f7`).
- **Completed milestones**:
  - **Core native arm64 port & first boot** (`odd/tasks/odin-sphere-mac.md`): static recompiler
    `recomp/`, arm64 SRT walker, 16 KiB host page tracking, KosmicKrisp Vulkan-on-Metal renderer,
    playable at ~60 FPS on Apple M2 Pro.
  - **On-device translation & packaging** (`odd/tasks/on-device-build.md`, `v0.3.1` / PRs #5–#8):
    distributable `.app`/`.dmg` (`OSL_GAME_DYLIB`) bundles `dcp_recompile` + runtime headers, checks
    Xcode Command Line Tools (`xcode-select --install`), translates and compiles `libosl_game.dylib`
    on first Play, and caches by SHA-256 in `~/Library/Application Support/Odin Sphere Leifthrasir/translated/`.
  - **Europe edition support** (`odd/tasks/europe-edition.md`, `v0.3.2` / PR #9): `CUSA05262` 1.00
    accepted in `OSL_GAME_DYLIB` builds, played and saved.
- **Verified editions on macOS**:
  - USA `CUSA05083` 1.00 (played, save loading verified).
  - Europe `CUSA05262` 1.00 (played, saving verified; selectable languages in Launcher → Gameplay →
    *Menu & Subtitles*: English, French, German, Spanish, Italian, Portuguese (Brazil)).

## Build, test & packaging (exact commands)

```sh
# 1. Distributable arm64 build (no game code inside; builds dcp_recompile + launcher + runtime)
tools/build-macos.sh --game-dylib

# 2. KosmicKrisp Vulkan-on-Metal ICD (from Mesa)
tools/build-kosmickrisp.sh

# 3. Package .app and .dmg in dist/ (runs check-bundle-no-game-code.sh automatically)
tools/package-macos.sh --build-dir build/cmake/macos-arm64-dylib --icd-dir build/kosmickrisp --dmg

# 4. Unit/integration tests
ctest --test-dir build/cmake/macos-arm64-dylib -R "osl-tests|osl-tiling|osl-isa|osl-log|osl-game-build-tests|osl-game-library-tests" --output-on-failure
cmake -S recomp -B build/recomp && cmake --build build/recomp -j && ctest --test-dir build/recomp --output-on-failure
tests/check_bundle_tests.sh
```

- **Local dev build with linked shards** (for personal machine only; never distribute):
  `cmake --build build/cmake/macos-arm64` (or `tools/build-macos.sh`); `package-macos.sh --allow-game-code`
  (cannot be combined with `--dmg`).
- **Known test quirk**: `tests/runtime_sync_tests.c` uses `<malloc.h>` (glibc/upstream) and is excluded
  from the macOS CTest regex above.

## Open items & roadmap

1. **Verification gaps**: later chapters and long sessions, gamepad & audio device coverage on macOS.
2. **Clean-Mac check** (`on-device-build.md` T8): test first launch in a clean macOS UTM VM (8 GB RAM,
   4 cores, no Homebrew, no Xcode CLT) to verify the CLT install prompt, compile time, and memory.
3. **Other editions & updates**: USA 1.01, Japan (`CUSA01290` 1.00/1.02), HK/Asia (`CUSA03873` 1.00),
   Europe 1.01 — each needs verification before enabling `runs_translated_on_device`.
4. **Launcher update feed**: currently disabled on macOS (no update feed yet).
5. **Known runtime/recompiler gaps**: rare unsupported x86-64 instructions (`cli`/`sti`/`int1`/`enter`/`vpmax*`),
   `fs:`/`gs:` memory-operand prefixes, fiber switch stub, and host-service callbacks into guest code
   not yet exercised.

## Key paths

- Specs & logs: `odd/tasks/odin-sphere-mac.md`, `odd/tasks/on-device-build.md`, `odd/tasks/europe-edition.md`
- Launcher & profiles: `launcher/launcher.cpp`, `launcher/game_profile.{h,cpp}`, `launcher/game_build.{h,cpp}`, `launcher/game_library.{h,cpp}`, `launcher/settings.cpp`
- Bridge & runtime: `src/recomp_host.{h,cpp}`, `src/loader.c`, `src/runtime_services.c`
- Recompiler: `recomp/{src,runtime,tools,tests}`
- Render: `gpu/shadps4/video_core/renderer_vulkan/vk_platform.cpp`, `gpu/shim/`
- Packaging & checks: `tools/build-macos.sh`, `tools/build-kosmickrisp.sh`, `tools/package-macos.sh`, `tools/check-bundle-no-game-code.sh`
