# Europe edition (CUSA05262 1.00) on macOS

Objective: the macOS app runs the Europe edition, now that the player's Mac translates their own game on first Play. Branch `feat/europe-edition` (from main d85f962, local). Delivery: ask-on-risk. Runners: `osl-tests` (tests/game_tests.cpp), `osl-game-library-tests`, and a boot with real data on an APFS clone.

## Specs
- S1: "dar soporte a la version EUR del OdinSphere": the Europe edition CUSA05262 1.00 installs, is accepted as playable, and runs in the macOS app.
- S2: the USA CUSA05083 1.00 keeps working as it does today, in both the default build and the OSL_GAME_DYLIB build. The default build (shards linked in) still plays USA only.
- S3: no code translated from the game is shipped (the Europe code is translated on the player's Mac like the USA code).
- S4 (assumption): other builds (USA 1.01, Japan, Asia, Europe 1.01) stay refused until each is tried.

## Tasks
- T1 (S1, S2) the launcher treats the Europe 1.00 build as playable in the OSL_GAME_DYLIB build only, and refuses it in the default build. Pending.
- T2 (S1, S3) real-data check on an APFS clone of the Europe install: install accepted, Play translates and compiles the Europe eboot, the game boots at 60 FPS with no unsupported lines, saving works. Needs the user for the last part. Pending.
- T3 (S1) text, docs and the README table say Europe is supported. Pending.

## Log
- L1 (2026-12-02): "ok" to starting the Europe edition after the on-device build was delivered (PRs #5-#8 merged, release v0.3.1 holds the clean DMG).
- L2 (2026-12-02, findings, read-only): the Europe install exists in the real data folder (prepared/CUSA05262-1.00, eboot.bin SHA-256 3e6b1741...). Its libc.prx and libSceFios2.prx are byte-identical to the USA ones (same SHA-256), so only the eboot differs (18,616,060 bytes against 18,581,052). dcp_recompile on the Europe eboot takes 3 s: 30,830 functions (USA 30,824), 459 unsupported instructions (USA 455), the same kinds. The profile of the Europe build already exists (launcher/game_profile.cpp, kTable mapping); the gate is PlayableBuilds(), which returns the first build only on Apple (the old reason, "recompiled from one eboot", no longer holds with the on-device build). Translation output kept in /Volumes/Mac_Nvme/osl-eur-test (game-derived, never committed).
