# HANDOFF — odin-sphere-mac (resume state for ANY CLI/session)

> One-screen resume document. Read this first, then the canonical spec
> `odd/tasks/odin-sphere-mac.md` (S/D/T + Log L1–L16) through `## Log`.
> Engram mirror (this harness only): project `rea`, observation id `1603`.
> Last updated: 2026-11-24 (T5 in progress, L23).

## Goal

Port **Odin Sphere Leifthrasir (PS4)** to **macOS native arm64** (Mac mini M2 Pro, macOS 27.2.1),
as a fork of `saulob/odin-sphere-leifthrasir-pc` v0.3.0 (GPL-2.0-or-later, HLE loader running the
original x86-64 eboot + shadPS4-derived Vulkan renderer), following the opencrown-mac pattern.

## Non-negotiable rules

- **Game files**: `CUSA05083/**` is gitignored, never committed/pushed, never read except via
  **user-authorized tool runs** (scan/recompile); only aggregate results reach the conversation.
- **License**: GPL-2.0-or-later (D1). Vendored `recomp/` from opencrown-mac is MIT
  (`recomp/LICENSE-NOTICE.md`, `opencrown-mac/docs/NOTICE.md`). OpenCrown loader/HLE/renderer
  code is NOT reusable (Nezara permission scoped to the OpenCrown release).
- **Process**: steps by steps — one phase at a time, verified, with the user's go-ahead.
  Reply language: **Spanish**.
- **No git push / no branch merge without the user asking.** Branch
  `feat/t3-macos-arm64` is local-only (origin/main = `8eaab9c`).
- **RDD is ON** (receipt-driven development): run `gentle_review assess` after each change;
  every `gentle_review*` call must pass `workspaceRoot=/Volumes/Mac_Nvme/Dev/rea/projects/odin-sphere-mac`.
- **Subagent edit surfaces**: never `gpu/third_party/**`, `third_party/**`, `CUSA05083/**`;
  never weaken warnings (no new `-Wno-*`), never remove sources/targets, no commit/add/push
  from subagents.

## Current state (2026-11-24)

- Repo: `https://github.com/Alountk/odin-sphere-mac` (private), workspace
  `/Volumes/Mac_Nvme/Dev/rea/projects/odin-sphere-mac`, branch `feat/t3-macos-arm64`, HEAD: see `git log` (latest T5 commits: a0675ca, b5bb175).
- Commit chain since `origin/main`: `d8c8cd2` → `dab9786` → `8e4d402` → `6fda7a4` → `d32799b`
  → `498b094` (vendor slice, accepted unreviewed per L13) → `d48616a` → `910c6df` → `4f2859f`
  → `d0be640` → `8aa6dcb` → `6891a50` → `69e4cee` (HEAD, spec L16).
- Tasks: **T1–T4 DONE** (T3 native review approved+acknowledged; T4 = ADR-0001 MoltenVK ICD).
  **T10 in progress**: phase a) vendored recomp/ DONE (498b094/d48616a), phase b) eboot
  scan/coverage DONE (L14), phase c) full recompile + loader ABI bridge DONE (8aa6dcb, L15/L16),
  phase d) differential vs Rosetta oracle DONE (L17: 9/9 incl. lift_diff under Rosetta) — **T10 COMPLETE**. Next: T5 → T6 → T7 → T8;
  T9 continuous.
- Review state: T3 lineage burned/approved; T10.a combined 7,028-line candidate →
  `lens_context_budget_exceeded` (split, no authority created); vendor slice accepted unreviewed
  (user, L13); L15/L16 assess = medium/under_budget → writer self-verification stands.

## Build & verification (exact commands)

```sh
# arm64 main build (native target)
cmake --build build/cmake/macos-arm64            # or: tools/build-macos.sh

# T3 regression set — exactly these 4 (ctest labels from T3; runtime_sync_tests is NOT among them)
ctest --test-dir build/cmake/macos-arm64 -R "osl-tests|osl-tiling|osl-isa|osl-log" --output-on-failure
#   known: tools/build-macos.sh --test alone fails on tests/runtime_sync_tests.c (<malloc.h>, glibc,
#   upstream file, pre-existing → T9 note)

# recomp standalone (recompiler + runtime tests) — expected 8/8 incl. "foreign"
cmake -S recomp -B build/recomp && cmake --build build/recomp -j && ctest --test-dir build/recomp --output-on-failure

# dump tools (ONLY with user authorization; aggregates only, never commit artifacts)
#   build/recomp/dcp_scan <eboot> [--lift out.cpp | --indirect | --show-jmp N]
#   build/recomp/dcp_recompile <module> <out_dir> --name eboot --shards 8 --allow-repo
#   artifacts: build/recomp-eboot/ (gitignored, 114MB), $TMPDIR/osl_eboot_lift.cpp
```

- **Target name pitfall**: ninja target is `CMakeFiles/odin_sphere_leifthrasir.dir/...` (note
  `leifthrasir`, NOT `leirthrasir` — a recurring typo that causes silent false-greens with empty
  scripts; always check the command file is non-empty and the .o timestamp appears).
- **x86_64 differential quirk**: full `OSL_ARCH=x86_64 tools/build-macos.sh` stops at the
  pre-existing `vk_frame_capture.cpp` / `to_chars` failure (L9 known issue) before compiling
  `loader.c`; compile the shared object directly instead:
  `ninja -C build/cmake/macos-x86_64 -t commands CMakeFiles/odin_sphere_leifthrasir.dir/src/loader.c.o | grep -E '\-c .*/loader\.c$' | tail -1 > /tmp/c.sh`
  then run it with cwd = `build/cmake/macos-x86_64` (ninja paths are build-dir-relative; create
  the output dir first). Result for L16: exit 0.

## T10 phase d — DONE (L17)

`build/recomp-x86_64` configured with `-DCMAKE_OSX_ARCHITECTURES=x86_64`; ctest 9/9 under Rosetta.

## T5 first boot — where we are (L18–L23)

State: **the game is playable on macOS arm64**: New Game, intro and the whole first chapter were played by hand (L22/L23), ~60 FPS, KosmicKrisp. Fixed since L20: native arm64
SRT walker (`srt_walker_a64.h`; these shaders do not even generate walkers), foreign calls pass int args 7..10, lifter
fall-through fix for overlapping decodes, 16 KiB host pages for GPU page tracking (`runtime_memory.c`,
`page_manager.cpp`), driver memory budget floor (`vk_instance.cpp`). Open: verify later chapters, performance profile, fiber
switch stub, host-service callbacks into guest code, remaining unsupported insns, perf, T8 packaging (bundle
KosmicKrisp), regenerate recompiled artifacts after any lifter change.

Dev launch recipe (all scratch OUTSIDE the repo; nothing of the game is ever committed):
```sh
S=<scratchpad>; BIN=build/cmake/macos-arm64/bin
# once: ICD beside the binary (renderer sets VK_DRIVER_FILES to the exe dir)
D=/opt/homebrew/share/android-commandlinetools/emulator/lib64/vulkan   # bundled KosmicKrisp (MoltenVK lacks nullDescriptor/robustBufferAccess2)
cp $D/libkosmickrisp_icd.json $BIN/ && ln -sf $D/libvulkan_kosmickrisp.dylib $BIN/
# once: install the game into a portable dir, then set renderer=vulkan and show_launcher=0 in $S/portable/user/osl.ini
OSL_PORTABLE_DIR=$S/portable $BIN/odin_sphere_leifthrasir --install $PWD/CUSA05083
OSL_PORTABLE_DIR=$S/portable DYLD_FALLBACK_LIBRARY_PATH=/opt/homebrew/lib $BIN/odin_sphere_leifthrasir --timeout 40
```
Recompiled artifacts (gitignored, regenerate after any lifter change; ~6 min main rebuild):
```sh
R=build/recomp/dcp_recompile
$R CUSA05083/eboot.bin build/recomp-eboot --name eboot --shards 8 --allow-repo
mkdir -p build/recomp-libc build/recomp-fios2
$R CUSA05083/sce_module/libc.prx build/recomp-libc --name libc --shards 4 --allow-repo
$R CUSA05083/sce_module/libSceFios2.prx build/recomp-fios2 --name fios2 --shards 4 --allow-repo
```
macOS facts: kernel Guard [0xfc0000000,0x7000000000); guest range [0x8000000000,0xfc00000000); host-low
[0x800000000,0xfc0000000); the loader runs on a worker thread, the Cocoa main thread serves launcher + window.
Other open items: fiber switch stub, host-service callbacks into guest code, cli/sti/int1/enter/vpmax* insns.

Notarization is permanently out of scope (free projects): ad-hoc signature only, see `docs/MACOS.md`.

## After T10 → T5 (first native boot) known gaps (L15)

1. Decoder drops `fs:`/`gs:` memory-operand prefixes — count empirically at first boot;
   GS/TCB design: saulob `attach()` grows TCB, `set_gs` stub `src/runtime_thread.c:123`.
2. Foreign bridge: no >6 integer args, no FP returns (runtime_resolve calls don't need them yet).
3. saulob service callbacks + `loader_thread` entries remain native-call sites (entry pointers
   are native C, not guest addresses — inconsistent with recompiled main entry).
4. Guest runs on the loader main stack (C++ nesting scales with guest recursion).
5. `drawIndirectCount` missing on MoltenVK (from T4 ADR-0001) — verify at first boot.
6. T3 advisory items open: R1-001, R4-001/002/003 (spec L10).

## Key paths

- Spec: `odd/tasks/odin-sphere-mac.md` · README roadmap · `docs/BUILD.md`, `docs/ADR-0001-*`, `docs/UPSTREAM-BASELINE.md`, `recomp/LICENSE-NOTICE.md`
- Bridge: `src/recomp_host.{h,cpp}` (includes C headers ×3), `src/loader.c` (guards ~:209, stack hoist ~:1277, init ~:1295, entry ~:1312)
- Recompiler: `recomp/{src,runtime,tools,tests}`, runtime seam refs: `dcp_rt.h:39-44` (Ctx), `dcp_dispatch.{h,cpp}`, `dcp_abi.h`, `dcp_foreign.{h,cpp}`, `tools/elf_reader.*`
- Render: `gpu/shadps4/video_core/renderer_vulkan/vk_platform.cpp:263-271` (ICD switch), `gpu/shim/`
- Sibling reference (read-only pattern source): `/Volumes/Mac_Nvme/Dev/rea/projects/opencrown-mac/` @ `4d182ca`
- Machine: Apple M2 Pro, 16 GB, macOS 27.2.1; brew arm64 `/opt/homebrew` (sdl3, vulkan-headers/loader 1.4.363.0, molten-vk 1.4.2, glslang, boost, fmt, zydis 4.1.1); VMA at `/usr/local/include/vk_mem_alloc.h`

## How to resume (any session)

1. Read this file + spec `odd/tasks/odin-sphere-mac.md` (through `## Log`).
2. `git log --oneline -5 && git status --short` — expect HEAD at the latest `docs(` commit on `feat/t3-macos-arm64`, clean tree.
3. Rebuild the todo list from the spec's Tasks section (ids may differ; match by task text).
4. Continue with T5 (first native boot; start from the known gaps below) — one phase at a time, verify, report.
