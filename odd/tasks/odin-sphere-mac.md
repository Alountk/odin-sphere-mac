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

## Tasks

- T1 (S5, D1-D3) Scaffold: folder, git repo, README with full roadmap, LICENSE GPL-2.0, GitHub private remote + initial push. — commit: pending
- T2 (S4, D4) Import upstream: add saulob remote, bring main history, map the tree (loader/, runtime/, gpu/shadps4/, launcher), record baseline docs. — commit: pending
- T3 (S2) macOS toolchain baseline: CMake + AppleClang build of launcher and tools on arm64; pin dependencies; document build steps in docs/. — commit: pending
- T4 (S2) Vulkan-on-macOS spike: evaluate MoltenVK (Vulkan 1.3) vs Metal path for gpu/shadps4 video core; decide with a written ADR. — commit: pending
- T5 (S2, S3) Loader/HLE on macOS: platform shims (reuse opencrown-mac compat.h experience, NOT its code — upstream OpenCrown has no license), first boot of user's decrypted dump to diagnostics. — commit: pending
- T6 (S2) Input/audio/saves parity: gamepad (DualSense/DualShock), audio device layer, save location under ~/Library. — commit: pending
- T7 (S2) Playable milestone: verified playthrough on Apple Silicon with the user's own dump. — commit: pending
- T8 (S2) Packaging: .app bundle, launcher UX, DMG, docs (install from own PKG), distribution. — commit: pending
- T9 (S4) Upstream sync: keep merges from saulob/odin-sphere-leifthrasir-pc flowing; contribute macOS fixes upstream where accepted. — commit: pending

## Log

- L1 (2026-11-23, user): "quiero hacer un proyecto de ingenieria inversa del juego Odin Sphere de PS4, he ayudado a hacer una version del OpenCrown PC para mac y ahora me gustaria hacer algo parecido con Odin Sphere aunque tenga que empezar de cero, si necesitas datos puedes buscar dentro de la carpeta de proyectos, ahi esta mi version de opencrown. Primero investiga si ya hay alguna version para pc de la que podamos tirar, igual que hicimos con Dragon crowns y su proyecto de Open Crown y si no seria empezar de 0. Crea una carpeta, un repositorio con un nombre un Readme con Roadmap de todo lo que vamos ha hacer, con licencia MIT. Vayamos Steps by steps."
- L2 (research, 2026-11-23): saulob/odin-sphere-leifthrasir-pc exists and is active (v0.3.0, pushed 2026-11-19). License check: saulob = GPL-2.0-or-later; Nezara/OpenCrown-PC = NO license (GitHub API license: null; opencrown-mac/docs/NOTICE.md:7 "ask the author before reusing it"); OpenCrown recomp/ is MIT (Alountk's own). shadPS4 is vendored inside saulob's repo with its own LICENSE.
- L3 (decisions, 2026-11-23): user chose via structured questions: fork de saulob → macOS (GPL-2.0+, MIT descartado), nombre odin-sphere-mac, remoto GitHub privado Alountk.
- L4 (evidence, 2026-11-23): opencrown-mac reuse value: ~21.9k LOC generic PS4 HLE/loader/net + Vanillaware engine formats (FTEX/FMBS/CRI in linux-port/src/formats/) shared with Odin Sphere — usable only with Nezara's permission; treated as reference-only for now (see T5).
