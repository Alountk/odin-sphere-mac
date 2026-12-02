# Europe edition (CUSA05262 1.00) on macOS

Objective: the macOS app runs the Europe edition, now that the player's Mac translates their own game on first Play. Branch `feat/europe-edition` (from main d85f962, local). Delivery: ask-on-risk. Runners: `osl-tests` (tests/game_tests.cpp), `osl-game-library-tests`, and a boot with real data on an APFS clone.

## Specs
- S1: "dar soporte a la version EUR del OdinSphere": the Europe edition CUSA05262 1.00 installs, is accepted as playable, and runs in the macOS app.
- S2: the USA CUSA05083 1.00 keeps working as it does today, in both the default build and the OSL_GAME_DYLIB build. The default build (shards linked in) still plays USA only.
- S3: no code translated from the game is shipped (the Europe code is translated on the player's Mac like the USA code).
- S4 (assumption): other builds (USA 1.01, Japan, Asia, Europe 1.01) stay refused until each is tried.

## Tasks
- T1 (S1, S2) [x] the launcher treats the Europe 1.00 build as playable in the OSL_GAME_DYLIB build only, and refuses it in the default build. Inline. Done in commit 245e119 plus the CMake definition below: GameBuild.runs_translated_on_device (USA 1.00 and Europe 1.00), BuildsAreTranslatedOnDevice(), PlayableBuilds() returns both in the on-device build and the first only otherwise; the library cache keeps one library per installed edition (manifest records the game folder; a test with two games, RED first: 3 failures). The definition OSL_GAME_DYLIB now reaches osl_launcher_core (the table lives there); without it the app still saw one playable build. Tests: osl-tests 8283/0 in the dylib build and 8282/0 in the default build (the test fails if the build mode and BuildsAreTranslatedOnDevice() disagree); osl-game-library-tests 64/0. The missing definition was found with real data, not by a RED test: the first boot still showed the USA path.
- T2 (S1, S3) [x] real-data check on an APFS clone of the Europe install: install accepted, Play translates and compiles the Europe eboot, the game boots at 60 FPS with no unsupported lines, saving works. Needs the user for the last part. Pending.
- T3 (S1) [x] README (requirements, supported editions, status table, roadmap) says Europe 1.00 is supported. The launcher's own refusal and install messages already list PlayableBuilds() dynamically (tested).

## Log
- L1 (2026-12-02): "ok" to starting the Europe edition after the on-device build was delivered (PRs #5-#8 merged, release v0.3.1 holds the clean DMG).
- L2 (2026-12-02, findings, read-only): the Europe install exists in the real data folder (prepared/CUSA05262-1.00, eboot.bin SHA-256 3e6b1741...). Its libc.prx and libSceFios2.prx are byte-identical to the USA ones (same SHA-256), so only the eboot differs (18,616,060 bytes against 18,581,052). dcp_recompile on the Europe eboot takes 3 s: 30,830 functions (USA 30,824), 459 unsupported instructions (USA 455), the same kinds. The profile of the Europe build already exists (launcher/game_profile.cpp, kTable mapping); the gate is PlayableBuilds(), which returns the first build only on Apple (the old reason, "recompiled from one eboot", no longer holds with the on-device build). Translation output kept in /Volumes/Mac_Nvme/osl-eur-test (game-derived, never committed).
- L3 (2026-12-02): user: "hazlo" (step 1 and the clone). Clone for the test: ~/Library/Application Support/Odin Sphere EUR test (APFS clone of game/prepared/CUSA05262-1.00, game/image/CUSA05262-1.00 and user/). With the fixed build, the packaged dylib app recognised the Europe build as valid and ready, Play translated and compiled the Europe eboot (library 0f1b26e7... in the clone), loaded it and the game started to its legal notice screen with no unsupported lines. Not yet checked: gameplay, FPS, saving, the Europe languages (user to try in the window).
- L4 (2026-12-02): user, after playing in the open window: "todo bien". T2 and T3 done; Europe 1.00 played and saved on the clone.
- L5 (2026-12-02): user: "sube la rama, abre el PR y mergea; release v0.3.2". Port version bumped to 0.3.2; PR, merge to main, then the release v0.3.2 with a clean DMG built from main.
