# On-device translation in the app (option B)

Objective: the app translates the player's own game on their Mac, so a distributed build carries no translated game code. Branch `feat/on-device-translation` (from `spike/on-device-llvm`; spike data in `on-device-translation.md`). Delivery: ask-on-risk (chain strategy pending). Runners: the standalone `recomp/` CTest suite and `osl-tests`. Forecast: about 2500 authored changed lines.

Superseded on 2026-12-02 by `on-device-build.md` (compile on the player's Mac instead of embedding LLVM). Nothing below is built.

## Specs
- S1: "que la propia app traduzca el juego": a build with the new option translates the installed game at run time, with no developer tools on the player's Mac.
- S2: "incluir LLVM": LLVM ships inside the app. The app keeps running on macOS 26.0 and links nothing from Homebrew.
- S3: "generar en el Mac del jugador las tablas de funciones".
- S4: "guardar el resultado para no repetir la espera".
- S5: the prepared kernel list is accepted "de forma provisional"; revisit it before publishing any build made this way. Kernel sources and bitcode are generated at build time from the developer's dump, under build/, and are never committed.
- S6: the default build does not change until option B is verified.
- S7 (from the spike's open items): saving, gameplay and an 8 GB Mac are verified before it replaces today's build. A distributed bundle is checked for translated game code.

## Tasks
- T1 (S2) pinned LLVM built from source as static libraries (AArch64 only, minimum macOS 26.0, no z3, zstd or libxml2). Homebrew's static libraries require macOS 27.2. Inline. Pending.
- T2 (S1) the IR emitter and kernel generator move from spikes/ into recomp/ as a library, with tests on synthetic code. Inline. Pending.
- T3 (S1, S3, S6) engine behind a CMake option, off by default: translate, compile, load in memory and register the three modules' function tables. Inline. Pending.
- T4 (S1, S6) app integration: with the option on and no C++ shards, the game starts from the installed files. Inline. Pending.
- T5 (S4) object cache, invalidated when the game files, translator, kernels or LLVM change; a damaged cache is rebuilt. Inline. Pending.
- T6 (S1) launcher progress and readable errors, including a form missing from the kernel list. Inline. Pending.
- T7 (S2, S5, S7) packaging: self-contained bundle, license notices, check for translated game code, corrected "no game data" wording. Inline. Pending.
- T8 (S7) gameplay with saving, first-start and cached-start times, memory, an 8 GB Mac. Needs the user. Pending.

## Log
- L1 (2026-12-01): after the spike ("todo perfecto"), to the question about the kernel list the user asked "podemos continuar así de momento, no? en el repo original que hicieron, no me acuerdo". The original (upstream/main dff2aba as last fetched) runs the game's x86-64 code directly and ships per-version tables of executable positions and some original bytes. To "¿Empezamos esa integración, aceptando la lista de forma provisional?" the user answered "dale".
- L2 (2026-12-01, finding): Homebrew LLVM 23.1.6 static libraries have minos 27.2 and need z3, zstd, zlib and libxml2; the app declares LSMinimumSystemVersion 26.0. Hence T1.
- L3 (2026-12-02): after the stop, the user chose to adopt opencrown-mac's approach ("si"); this plan is replaced by `on-device-build.md`. Option B stays recorded as an alternative.
