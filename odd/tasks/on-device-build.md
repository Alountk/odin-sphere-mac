# Build the translated game on the player's Mac

Objective: a distributed app carries no code translated from the game; the player's Mac translates and compiles the player's own copy the first time, as opencrown-mac does. Branch `feat/on-device-translation` (local, unpushed). Delivery: ask-on-risk, chain strategy `stacked-to-main` (user: "si", 2026-12-02). Runners: the standalone `recomp/` CTest suite, `osl-tests`, and the scripts in `tools/`. Forecast: about 1200 authored changed lines. Replaces the LLVM-in-the-app plan in `on-device-translation-app.md`.

## Specs
- S1: "ese código debe de generarse pero solo cuando adjuntamos el juego": a distributed bundle contains no code translated from the game. The translation is generated on the player's Mac from the installed game.
- S2: the only thing the player installs is the Xcode command line tools. No `cmake`, no Homebrew. If they are missing, the launcher says so and how to install them.
- S3: the first Play translates and compiles the game and keeps the result in the player's data folder; later starts do not repeat it. The cache is rebuilt when the game files, the translator, the runtime headers or the compiler change, and when it is damaged.
- S4: progress and readable errors in the launcher: steps, a progress bar, cancel, and a refusal before starting when the disk is too small or the memory is low for the chosen number of parallel compilers.
- S5: the translated game is a library built on the player's Mac and loaded by the app. The default build (shards linked into the executable) keeps working until the new mode is verified.
- S6: the packaging script checks that the bundle holds no translated game code, and the "no game data" wording in the README, the third-party notices and the script comment is made true for this mode.
- S7 (assumption, from the measurement of 2026-12-02): one shard compiles in 112 s with 1.4 GB at `-O2` without debug information (464 s with it in the current build). To be confirmed on the whole game and on a Mac with 8 GB.

## Tasks
- T1 (S1, S2) [x] the translator ships in the bundle as a helper program (`dcp_recompile` and its tables), with the runtime headers it needs. Inline. Done in the commit below: `dcp_recompile` builds in the main build (option OSL_BUILD_RECOMP_TOOL, on by default; the app executable is unchanged); package-macos.sh copies it to Contents/Helpers and the runtime headers to Resources/recomp/runtime. Evidence: the bundled helper links only @rpath Zydis/Zycore and system libraries, the bundle verifies and is signed, and translating the real eboot, libc and Fios2 with it gives output byte-identical to the shards in use (diff -rq).
- T2 (S2, S3, S4) a build step in the launcher: finds `clang++` through `xcrun`, translates the three modules, compiles shards in parallel (jobs from cores and memory), links `libosl_game.dylib`, signs it ad hoc; cancel leaves only a partial folder. Inline. Pending.
- T3 (S5) the app loads the library: the executable exports the runtime symbols, `recomp_host.cpp` resolves `dcp_register_*` from the loaded library; CMake option off by default. Inline. Pending.
- T4 (S3) cache key and invalidation, damaged cache rebuilt. Inline. Pending.
- T5 (S4) launcher page: steps, progress, errors (no command line tools, low disk, low memory, unsupported game version). Inline. Pending.
- T6 (S1, S6) packaging: bundle without translated code, scan that proves it, corrected wording and notices. Inline. Pending.
- T7 (S3, S5, S7) verification: same boot and play as the current build, saving tested, first-start and cached-start times, memory, an 8 GB Mac if available. Needs the user. Pending.

## Log
- L1 (2026-12-01, after the stop): "y como lo resolvimos en el proyecto de opencrown?" Verified in opencrown-mac docs/MAC.md:67: the DMG holds the launcher and a copy of the source tree; the first run recompiles the player's dump and builds the game on their Mac; "No game files are inside it."; the generated output is never committed or distributed (odd/tasks/arm64-static-recomp.md S4).
- L2 (2026-12-02): to "¿Quieres que lo adoptemos así en odin-sphere-mac, con un DMG sin código traducido que compile en el Mac del jugador?" the user answered "si". To "¿Preparo el plan de esta opción?" the user answered "hazlo".
- L3 (2026-12-02, measurement): eboot_000.cpp (14.7 MB) with `clang++ -std=c++20 -O2 -DNDEBUG -w`: 111.93 s real, 1.45 GB maximum resident set. The current build (RelWithDebInfo) took 464 s for it; all 19 game objects added up to 3,762 s of CPU. Output kept in build/spike-c/ (game-derived, never committed).
- L4 (2026-12-02): to "¿Empiezo por la T1 con la estrategia apilada sobre `main`?" the user answered "si". T1 done; translating the whole game (eboot 30,824 functions, libc, Fios2) takes seconds, so the compile step is the whole cost. The output folder must exist before `dcp_recompile` runs (it does not create it): T2 creates it.
