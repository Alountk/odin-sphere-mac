# Merge upstream v0.4.0

Branch `feat/upstream-v0.4.0` (main stays untouched). Upstream: saulob/odin-sphere-leifthrasir-pc v0.4.0 (11 commits). Engram mirror: pending (Engram unavailable).

## Specs
- S1: bring the upstream changes into the macOS port without breaking `main`.
- S2: the macOS build compiles and the macOS tests keep their previous results.
- S3: saves and the new controller remapping are checked in the game before this reaches `main`.

## Tasks
- T1 (S1) inline, done: merge `upstream/main`, 11 conflicts resolved. README and .recomp.json keep the macOS version.
- T2 (S2) inline, done: build and tests.
- T3 (S3) pending: in-game check by the user (saves page, remapping, window size, Exit Game).
- T4 pending: README mention of the Saves page and controller bindings, after T3.

## Log
- L1: "revisa el repositorio principal y mira si tiene cambios que nos tenemos que traer" / "mientras no rompamos la rama principal me parece bien".
- L2 (2026-12-28): saves backed up to dist/save-backup-2026-12-28 before the merge.
- L3: macOS fixes needed: Metal surface cast (Homebrew vulkan-headers 1.4.370), shop memory read through mach, field order in GameBuild, one size_t in button_remap_tests, two source checks in game_tests.
- L4: not run on macOS: key-door tests (Linux/Windows x86 code); runtime tests do not build (files untouched by the merge). Failing: shop tests (2), ui-text tests (2 checks: texts without pt-BR).
- L5: review granted by the user, but native START stopped with lens_context_budget_exceeded (135 files, 15741 lines): no review was run for this merge.
