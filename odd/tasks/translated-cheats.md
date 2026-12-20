# Cheats in the translated game (macOS)
Objective: the cheats chosen in the launcher or the in-game menu take effect in the translated game. Branch: feat/translated-cheats. Delivery: ask-on-risk, one PR per slice. Runner: `osl-tests`, `osl-game-library-tests`, `osl-resolution-hook-tests` from `tools/build-macos.sh --game-dylib`, plus the translator tests in `recomp/tests`.

## Specs
- S1 "me he comido una fruta y me ha dado la misma experiencia todo esto debe de estar en codigo de x86": the cheats write x86 into the loaded image, which the translated arm64 code never reads; they must act on the translated game.
- S2 Slice 1, Refined engine, the six cheats whose sites are same-length byte patches (`changed_size == 0`): Max Gold Gain (P3, P6), Max Phozon Gain (P4), No AP Consumption (P5), Infinite PP (P7), Infinite POW (P2), Infinite Arrows (P1). Turning one on or off in the launcher or in the game menu switches it at once, as before.
- S3 One translated library serves every combination of cheats: no retranslation when a cheat is switched (same rule as the resolution, F2/S2 of translated-resolution.md). The library key includes the patch list.
- S4 With every cheat off the game behaves as before, and a build the scan cannot place keeps working: its cheats are unavailable, as today.
- S5 Out of scope for this slice (own tasks later): Infinite Health (H1 has new code, 52 bytes), Experience Multiplier (E1 has new code), every Classic-engine site (all have new code), skip intro, bookshelf unlock, title menu exit.

## Tasks
- T1 S2: translator directive `bytes <hex instruction start> <hex offset> <hex expected> <hex replacement>` (the start comes from the cheat scan: the region start is an instruction boundary) in the patch list: bytes anywhere inside ONE instruction (P1 and P2 change one byte in the middle of a VEX instruction); the translator finds the instruction, checks the expected bytes, applies the change and registers the usual switchable patch. Tests in recomp/tests. Inline. done (recomp ctest 8/8)
- T2 S2 S3 S4: the launcher builds the cheat patch lines from the same scan the build diagnostics use (`ScanCheats`), for the Refined sites with no new code, and joins them with the resolution sites in the eboot patch list (key and translation). Inline. done: CheatPatchList on the real Europe 1.01 eboot gives 7 lines and the real translator accepts them with the 17 resolution sites; osl-cheats-tests (built for arm64 for the first time: x86-only guards added) 3613 checks.
- T3 S2 S4: arm64 loader and `runtime_cheats`: scan without installing x86 stubs, remember each cheat's patch offsets, and `Publish()` switches them with `set_patch`. Availability: only the cheats covered; Health, Experience and everything Classic say "unavailable in the translated game". Inline. done (runtime_cheats_use_patches / runtime_cheats_apply / recomp_set_patch, tests with a fake switch)
- T4 S1 S2: check on screen with the user's game: gold, phozon, AP, PP, POW, arrows; every cheat off equals before. Risk: delivery (item 5, changes what is translated, retranslation once) and item 3 for the patch-list format. pending

## Log
- L1 2026-12-20 user: "dale" (to: "¿Empiezo por los trucos?"). Earlier, finding F11: "me he comido una fruta y me ha dado la misma experiencia todo esto debe de estar en codigo de x86".
- L2 2026-12-20 Evidence (src/cheats.c dumped site by site): Refined P1..P7 all have changed=0 and patch_size 1..6 inside one instruction; H1 changed=52, E1 changed=35; Classic sites mostly changed=31..60. The patch list accepts one whole instruction per line, so P1/P2 (one byte of a VEX instruction) need the `bytes` directive. The runtime already has the switch point: runtime_cheats.cpp `Publish()` writes the flag byte per cheat.
