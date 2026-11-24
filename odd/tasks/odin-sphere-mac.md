# odin-sphere-mac — macOS port of Odin Sphere Leifthrasir (PS4)

Fork of saulob/odin-sphere-leifthrasir-pc (GPL-2.0-or-later) targeting macOS, following the
opencrown-mac pattern (fork of an existing PC port, ported to run natively on Apple Silicon).
This document is the specification workers read before editing; the public roadmap lives in README.md.

## Specs

- S1: "quiero hacer un proyecto de ingenieria inversa del juego Odin Sphere de PS4"
- S2: "he ayudado a hacer una version del OpenCrown PC para mac y ahora me gustaria hacer algo parecido con Odin Sphere aunque tenga que empezar de cero"
- S3: "si necesitas datos puedes buscar dentro de la carpeta de proyectos, ahi esta mi version de opencrown"
- S4: "Primero investiga si ya hay alguna version para pc de la que podamos tirar, igual que hicimos con Dragon crowns y su proyecto de Open Crown y si no seria empezar de 0."
- S5: "Crea una carpeta, un repositorio con un nombre un Readme con Roadmap de todo lo que vamos ha hacer, con licencia MIT."
- S6: "Vayamos Steps by steps."

Resolved decisions (user, session 2026-11-23):

- D1 (overrides the "MIT" wording in S5): base = **fork of saulob/odin-sphere-leifthrasir-pc ported
  to macOS**, so the repository license is **GPL-2.0-or-later** (upstream LICENSE; MIT impossible
  for a derivative). User chose this option after seeing the license conflict explicitly.
- D2: repository and folder name = **odin-sphere-mac** (folder: projects/odin-sphere-mac).
- D3: remote = **GitHub private repo under Alountk**, pushed by this session with gh.
- D4 (research outcome of S4): an existing PC version DOES exist — saulob/odin-sphere-leifthrasir-pc
  (v0.3.0, 2026-11-19, 223 stars, GPL-2.0-or-later, C++, Windows native + experimental Linux,
  NO macOS). It is HLE-style: loader runs the original PS4 x86-64 eboot with shadPS4-derived Vulkan
  renderer. Supported builds: CUSA05083 USA 1.00/1.01, CUSA01290 JP 1.00/1.02, CUSA05262 EU 1.00/1.01,
  CUSA03873 HK/Asia 1.00. No game files may ever be committed; the user supplies their own dump.
- D5 (user "hazlo", 2026-11-23, plan revision): two-stage macOS strategy — **Rosetta 2 fast path**
  (x86_64 Mach-O build → loader/HLE → playable → packaged) then **native arm64 via static
  recompilation** with our own MIT recompiler from opencrown-mac (`linux-port/recomp/`, MIT per
  opencrown-mac/docs/NOTICE.md:11-16), bridged to saulob's GPL runtime (MIT code inside a GPL-2.0+
  repo is compatible). Reuse note: opencrown-mac packaging scripts/tests are MIT; OpenCrown
  loader/HLE/renderer code is NOT reusable without a NEW permission from Nezara (existing
  permission is scoped to the OpenCrown macOS release, NOTICE.md:1+7) — and is not needed, since
  the saulob fork provides its own GPL loader/HLE for this game. Rationale: Rosetta 2 full support
  ends with macOS 27 (macOS 28, fall 2027, keeps it for legacy software only).
- D6 (user, 2026-11-24, supersedes D5's ORDERING — D5's reuse rules stay unchanged): **native
  arm64 is the primary target from T3 on**; the Rosetta x86_64 stage is demoted to an optional
  differential-test oracle. Evidence (L8): the machine is a Mac mini M2 Pro (arm64, verified with
  sysctl); macOS 27 Golden Gate is the last release with full Rosetta support (Apple, 2026-09:
  macOS 28 ends general-purpose translation, warnings already from macOS 26.4); and the
  opencrown-mac precedent — that fork ships native arm64 via static recompilation ("Checked at
  60 fps on an M2 Pro"), instruction-differential-tested against Rosetta (1,287 cases, 0 failures),
  graphics over Metal — plus the user's own recorded decision in
  opencrown-mac/odd/tasks/arm64-static-recomp.md S6 (chose "el camino B" = native arm64 precisely
  because Rosetta ends after macOS 27). Effect: T3 targets arm64 (all Darwin portability fixes are
  arch-independent and carry over), T10 moves BEFORE T5, T5/T7/T8 become native arm64, and the
  local x86_64 dependency prefix is abandoned (/usr/local not writable, legacy Intel Homebrew
  dead without sudo; arm64 brew dependencies are already installed).

## Tasks

Delivery order after D6: T1 → T2 → T3 → T4 → **T10** → T5 → T6 → T7 → T8; T9 continuous.

- T1 (S5, D1-D3) Scaffold: folder, git repo, README with full roadmap, LICENSE GPL-2.0, GitHub private remote + initial push. — commit: cffa74a
- T2 (S4, D4) Import upstream: add saulob remote, bring main history, map the tree (loader/, runtime/, gpu/shadps4/, launcher), record baseline docs. — commits: 81a47a9 (CUSA*/ dump ignore per user), 6ec253d (history import), 844cdc4 (docs/UPSTREAM-BASELINE.md)
- T3 (S2, D5→D6) macOS toolchain baseline (**native arm64**): CMake + AppleClang build of the port as Mach-O arm64 on Apple Silicon against the already-installed arm64 brew dependencies; launcher and tools build and link; document build steps in docs/. The x86_64/Rosetta build remains an optional differential-test oracle (deferred — would need its own x86_64 dependency prefix; /usr/local is not writable and the legacy Intel Homebrew is dead). — commits: cdf0d72 (build/toolchain + D6 gate), 357d94f (Darwin/arm64 source guards + tests); DONE 2026-11-24 (L9): build exit 0, Mach-O arm64, tests 4/4 green; build steps documented in docs/BUILD.md
- T4 (S2) Vulkan-on-macOS spike: evaluate MoltenVK (Vulkan 1.3) vs Metal path for gpu/shadps4 video core; decide with a written ADR. — commit: pending
- T5 (S2, S3, D6) Loader/HLE on macOS (native arm64): platform shims (reuse opencrown-mac compat.h EXPERIENCE, not its OpenCrown-derived code — Nezara permission is scoped to the OpenCrown macOS release), guest entry through the recompiled eboot produced by T10, first boot of user's decrypted dump to diagnostics. — commit: pending
- T6 (S2) Input/audio/saves parity: gamepad (DualSense/DualShock), audio device layer, save location under ~/Library. — commit: pending
- T7 (S2, D6) Playable milestone (**native arm64**): verified playthrough on Apple Silicon with the user's own dump; the x86_64/Rosetta build may serve as differential reference while macOS 27 lasts. — commit: pending
- T8 (S2, D6) Packaging (native arm64 stage): .app bundle arm64, launcher UX, DMG, docs (install from own PKG), distribution. — commit: pending
- T9 (S4) Upstream sync: keep merges from saulob/odin-sphere-leifthrasir-pc flowing; contribute macOS fixes upstream where accepted. — commit: pending (continuous)
- T10 (S2, D5→D6) Static recompilation of the guest (native arm64): reuse linux-port/recomp/ from opencrown-mac (MIT, NOTICE.md:11), adapt it to the Odin Sphere eboot (scan, coverage, differential checks against the Rosetta reference), write the ABI bridge to saulob's runtime. Delivery order: **immediately after T4 and BEFORE T5** — the first native boot needs the recompiled guest (supersedes D5's "after T8"). — commit: pending

## Log

- L1 (2026-11-23, user): "quiero hacer un proyecto de ingenieria inversa del juego Odin Sphere de PS4, he ayudado a hacer una version del OpenCrown PC para mac y ahora me gustaria hacer algo parecido con Odin Sphere aunque tenga que empezar de cero, si necesitas datos puedes buscar dentro de la carpeta de proyectos, ahi esta mi version de opencrown. Primero investiga si ya hay alguna version para pc de la que podamos tirar, igual que hicimos con Dragon crowns y su proyecto de Open Crown y si no seria empezar de 0. Crea una carpeta, un repositorio con un nombre un Readme con Roadmap de todo lo que vamos ha hacer, con licencia MIT. Vayamos Steps by steps."
- L2 (research, 2026-11-23): saulob/odin-sphere-leifthrasir-pc exists and is active (v0.3.0, pushed 2026-11-19). License check: saulob = GPL-2.0-or-later; Nezara/OpenCrown-PC = NO license (GitHub API license: null; opencrown-mac/docs/NOTICE.md:7 "ask the author before reusing it"); OpenCrown recomp/ is MIT (Alountk's own). shadPS4 is vendored inside saulob's repo with its own LICENSE.
- L3 (decisions, 2026-11-23): user chose via structured questions: fork de saulob → macOS (GPL-2.0+, MIT descartado), nombre odin-sphere-mac, remoto GitHub privado Alountk.
- L4 (evidence, 2026-11-23): opencrown-mac reuse value: ~21.9k LOC generic PS4 HLE/loader/net + Vanillaware engine formats (FTEX/FMBS/CRI in linux-port/src/formats/) shared with Odin Sphere — usable only with Nezara's permission; treated as reference-only for now (see T5).
- L5 (2026-11-23, user): "hazlo" — approving the plan revision proposed in session: "actualizo el README y la spec para que las fases 3–6 reflejen este plan (Rosetta como vía rápida, recomp arm64 como objetivo nativo, y nota de qué es reusable de opencrown-mac)". Trigger: user asked "entonces si en este proyecto hace lo mismo no podemos aprovechar nada de lo que tenemos hecho en nuestro proyecto de opencrown?"; answer established NOTICE.md facts (fork used with Nezara's permission for the OpenCrown macOS release only; recomp/ + packaging scripts MIT) and the Rosetta 2 deprecation timeline. Effected as D5 + T3/T5/T7/T8 revisions + new T10.
- L6 (2026-11-23, user): "Siguiente (dentro del proyecto esta la carpeta del juego CUSA05083, recuerda no subirla y ponerla en el gitignore)" — T2 start + dump protection. Effected: .gitignore CUSA*/ pattern (81a47a9, verified ignored via git check-ignore, never tracked), upstream fetch + merge --allow-unrelated-histories -X ours (6ec253d, upstream/main dff2aba v0.3.0), tree map recorded in docs/UPSTREAM-BASELINE.md (844cdc4).
- L7 (2026-11-23, user): review disposition for the import candidate (9b259c4..c4fc445, 1,053 paths / 510,865 lines): native START failed `lens_context_budget_exceeded` (provider stop, terminal — no review authority created, retry of that exact candidate cannot succeed; reduced-scope assess of the authored docs 6ec253d..HEAD = passive, no review due). User chose via question: "Aceptar sin revisar (recomendado)" → import chunk accepted unreviewed (upstream v0.3.0 is published/released code); native review formally recorded as unavailable for this candidate (outcome_source: explicit). T3 onward review normally.
- L8 (2026-11-24, user): "este pc recuerda que es un mac mini m2 pro, la arquitectura no es la idonea, has mirado el proyecto de open crown? porque parece que no has dado por echo la architectura del proyecto del que tiramos pero no has mirado las specs de los ultimos mac o el mio. Tenlo en cuenta y continua o vuelve al punto de implementacion de esto" — Effected as D6. Evidence same turn: machine = Apple M2 Pro, 10 cores, 16 GB, macOS 27.2.1 Golden Gate, Rosetta 2 present (sysctl/sw_vers); Apple 2026-09 statements: macOS 27 last with full Rosetta support, macOS 28 ends general-purpose translation, macOS 26.4+ warns on Rosetta apps; opencrown-mac README/docs: native arm64 static recomp ("Checked at 60 fps on an M2 Pro"), differential vs Rosetta 1,287 cases 0 failures, Metal — plus user's own decision opencrown-mac/odd/tasks/arm64-static-recomp.md S6. Abandoned: local x86_64 dependency prefix (x86_64 link was blocked: /usr/local unwritable, legacy Intel brew dead without sudo).
- L9 (2026-11-24, T3 done — evidence): native arm64 build green: `./tools/build-macos.sh` exit 0 → `build/cmake/macos-arm64/bin/odin_sphere_leifthrasir`, `lipo -archs` = arm64 (script verification + file(1) agree). Work slices: cdf0d72 (build/toolchain) + 357d94f (sources + tests) = 1,009 authored lines — past the ~400-line reviewable-slice guide; recorded here as the slice boundary, delivery shape (single vs chained PR) to decide at publishing. Differential x86_64 build of the legacy tree: every touched file compiles; sole failure `vk_frame_capture.cpp` — untouched, pre-existing stale-tree availability issue (`std::to_chars` introduced macOS 13.3); known issue recorded in docs/BUILD.md, relevant only to the optional oracle. Test suite 4/4 green on arm64: osl-tests 8,251 checks 0 failures (incl. 8×9 build feature parity), osl-tiling 1,584 checks 0 failed, osl-isa and osl-log passed; the 7 CPUID host-probe cases in osl-isa-tests skip with "skipped: CPUID is x86-only" (honest arm64 degradation; tests diff +32/−0, x86 paths byte-identical). Fail-fast arm64 stubs recorded as T5 items: enter_on_stack, osl_fiber_switch/osl_fiber_start. Infra notes: native assess ran only after passing workspaceRoot to the subrepo (session cwd is the org repo `rea/`, where projects/ is untracked); stray in-source `gpu/CMakeFiles/` scratch removed and gitignored; the test-suite unit was delegated to gentle-ai-worker per the context backstop (surfaces: tests/isa_tests.c, tests/game_tests.cpp), self-verification stands per the assess plan (no independent verifier required, no high-risk escalation).
- L10 (2026-11-24, T3 native review — APPROVED): RDD assess on committed range 8eaab9c..0cd4917 (37 paths, 1,081 lines) → nativeRisk high (signal: executable shell script tools/build-macos.sh), reviewDue=true; tier high, correction budget 200, four lenses (risk, resilience, readability, reliability). Forecast relayed: transport pi_host_relay, 4 model runs (acknowledged, mutation_performed=false on forecast). All 4 reviewers completed (mimo-v2.6-flash, stop): state approved via native-last-event-closure, zero corrections. Acknowledgement executed: authority burned (burn_evidence gentle-ai.review-acknowledged/v1); delivery = ordinary repository policy (push remains the user's decision). 15 advisory findings, every one informational/separate-later-work: R1-001 build-macos.sh:76, R1-002 runtime_memory.c:338, R2-001 osl_darwin_compat.h:17, R2-002 loader.c:890-896, R2-003 deps-macos-x86_64.sh:1, R2-004 osl_threads.h:47-54, R3-arm64-fiber-stub-exit70 runtime_fiber.c:109-123, R3-darwin-getrusage-stime-zero runtime_kernel.c:266-276, R3-hostclock-second-no-coarse runtime_kernel.c:61-63, R3-mutex-timedlock-busy-poll runtime_mutex.c:143-156, R3-set-gs-fail-fast runtime_thread.c:122-128, R4-001 runtime_audio.c:57-65, R4-002 runtime_mutex.c:143-154, R4-003 runtime_memory.c:390-398, R4-004 loader.c:726-744 — full reviewer claims live in the review store (.git/gentle-ai) and were relayed to the user.
