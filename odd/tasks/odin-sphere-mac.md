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

## Tasks

- T1 (S5, D1-D3) Scaffold: folder, git repo, README with full roadmap, LICENSE GPL-2.0, GitHub private remote + initial push. — commit: cffa74a
- T2 (S4, D4) Import upstream: add saulob remote, bring main history, map the tree (loader/, runtime/, gpu/shadps4/, launcher), record baseline docs. — commits: 81a47a9 (CUSA*/ dump ignore per user), 6ec253d (history import), 844cdc4 (docs/UPSTREAM-BASELINE.md)
- T3 (S2, D5) macOS toolchain baseline (Rosetta 2 path): CMake + AppleClang build of the port as Mach-O x86_64 on Apple Silicon; launcher and tools build and start under Rosetta 2; pin dependencies; document build steps in docs/. — commit: pending
- T4 (S2) Vulkan-on-macOS spike: evaluate MoltenVK (Vulkan 1.3) vs Metal path for gpu/shadps4 video core; decide with a written ADR. — commit: pending
- T5 (S2, S3, D5) Loader/HLE on macOS under Rosetta 2: platform shims (reuse opencrown-mac compat.h EXPERIENCE, not its OpenCrown-derived code — Nezara permission is scoped to the OpenCrown macOS release), first boot of user's decrypted dump to diagnostics. — commit: pending
- T6 (S2) Input/audio/saves parity: gamepad (DualSense/DualShock), audio device layer, save location under ~/Library. — commit: pending
- T7 (S2, D5) Playable milestone under Rosetta 2: verified playthrough on Apple Silicon with the user's own dump. — commit: pending
- T8 (S2, D5) Packaging (x86_64/Rosetta stage): .app bundle, launcher UX, DMG, docs (install from own PKG), distribution. — commit: pending
- T9 (S4) Upstream sync: keep merges from saulob/odin-sphere-leifthrasir-pc flowing; contribute macOS fixes upstream where accepted. — commit: pending (continuous)
- T10 (S2, D5) Native arm64 via static recompilation: reuse linux-port/recomp/ from opencrown-mac (MIT, NOTICE.md:11) + write the ABI bridge to saulob's runtime; replace the Rosetta 2 dependency before macOS 28. Delivery order: Phase 8, after T8. — commit: pending

## Log

- L1 (2026-11-23, user): "quiero hacer un proyecto de ingenieria inversa del juego Odin Sphere de PS4, he ayudado a hacer una version del OpenCrown PC para mac y ahora me gustaria hacer algo parecido con Odin Sphere aunque tenga que empezar de cero, si necesitas datos puedes buscar dentro de la carpeta de proyectos, ahi esta mi version de opencrown. Primero investiga si ya hay alguna version para pc de la que podamos tirar, igual que hicimos con Dragon crowns y su proyecto de Open Crown y si no seria empezar de 0. Crea una carpeta, un repositorio con un nombre un Readme con Roadmap de todo lo que vamos ha hacer, con licencia MIT. Vayamos Steps by steps."
- L2 (research, 2026-11-23): saulob/odin-sphere-leifthrasir-pc exists and is active (v0.3.0, pushed 2026-11-19). License check: saulob = GPL-2.0-or-later; Nezara/OpenCrown-PC = NO license (GitHub API license: null; opencrown-mac/docs/NOTICE.md:7 "ask the author before reusing it"); OpenCrown recomp/ is MIT (Alountk's own). shadPS4 is vendored inside saulob's repo with its own LICENSE.
- L3 (decisions, 2026-11-23): user chose via structured questions: fork de saulob → macOS (GPL-2.0+, MIT descartado), nombre odin-sphere-mac, remoto GitHub privado Alountk.
- L4 (evidence, 2026-11-23): opencrown-mac reuse value: ~21.9k LOC generic PS4 HLE/loader/net + Vanillaware engine formats (FTEX/FMBS/CRI in linux-port/src/formats/) shared with Odin Sphere — usable only with Nezara's permission; treated as reference-only for now (see T5).
- L5 (2026-11-23, user): "hazlo" — approving the plan revision proposed in session: "actualizo el README y la spec para que las fases 3–6 reflejen este plan (Rosetta como vía rápida, recomp arm64 como objetivo nativo, y nota de qué es reusable de opencrown-mac)". Trigger: user asked "entonces si en este proyecto hace lo mismo no podemos aprovechar nada de lo que tenemos hecho en nuestro proyecto de opencrown?"; answer established NOTICE.md facts (fork used with Nezara's permission for the OpenCrown macOS release only; recomp/ + packaging scripts MIT) and the Rosetta 2 deprecation timeline. Effected as D5 + T3/T5/T7/T8 revisions + new T10.
- L6 (2026-11-23, user): "Siguiente (dentro del proyecto esta la carpeta del juego CUSA05083, recuerda no subirla y ponerla en el gitignore)" — T2 start + dump protection. Effected: .gitignore CUSA*/ pattern (81a47a9, verified ignored via git check-ignore, never tracked), upstream fetch + merge --allow-unrelated-histories -X ours (6ec253d, upstream/main dff2aba v0.3.0), tree map recorded in docs/UPSTREAM-BASELINE.md (844cdc4).
- L7 (2026-11-23, user): review disposition for the import candidate (9b259c4..c4fc445, 1,053 paths / 510,865 lines): native START failed `lens_context_budget_exceeded` (provider stop, terminal — no review authority created, retry of that exact candidate cannot succeed; reduced-scope assess of the authored docs 6ec253d..HEAD = passive, no review due). User chose via question: "Aceptar sin revisar (recomendado)" → import chunk accepted unreviewed (upstream v0.3.0 is published/released code); native review formally recorded as unavailable for this candidate (outcome_source: explicit). T3 onward review normally.
