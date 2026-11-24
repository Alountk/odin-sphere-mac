# odin-sphere-mac

**Odin Sphere Leifthrasir (PS4) running natively on macOS** — an Apple Silicon port of
[saulob/odin-sphere-leifthrasir-pc](https://github.com/saulob/odin-sphere-leifthrasir-pc).

> **Status: foundation (Phase 0).** Repository, research and roadmap are in place; no ported code yet.
> Follow the roadmap below — we go step by step.

## What this is

A native macOS port in the same style as the OpenCrown → opencrown-mac effort: the game's own
x86-64 PS4 code runs directly on your Mac's CPU through a loader and a replacement layer for the
PS4 system libraries (HLE). It is **not an emulator**.

- **Base:** fork of saulob's PC port (Windows native, Linux experimental), which already runs the
  original eboot with a shadPS4-derived Vulkan renderer.
- **Target:** macOS on Apple Silicon — **native arm64 first**, built by statically recompiling the
  eboot (the opencrown-mac approach): Rosetta 2's full support ends with macOS 27, and macOS 28
  ends general-purpose translation, so an x86-64 build is kept only as an optional
  differential-test reference while Rosetta lasts.
- **Graphics path:** to be decided by a spike — MoltenVK (Vulkan 1.3 on Metal) vs a Metal backend
  (Phase 3 ADR).

**No game files are included, and none will ever be.** You need your own legally obtained
Odin Sphere Leifthrasir PS4 package (decrypted dump). Supported upstream builds:

| Region | Title ID | Versions |
|---|---|---|
| USA | `CUSA05083` | 1.00, 1.01 |
| Japan | `CUSA01290` | 1.00, 1.02 |
| Europe | `CUSA05262` | 1.00, 1.01 |
| Hong Kong / Asia | `CUSA03873` | 1.00 |

Odin Sphere Leifthrasir and its assets belong to Vanillaware / Atlus / Sega. This project is a
fan-made, independent reverse-engineering effort, not affiliated with or endorsed by them.

## Why this base (research summary)

Investigated before starting (see `odd/tasks/odin-sphere-mac.md`, Log L2–L4):

- **A PC version already exists**: [saulob/odin-sphere-leifthrasir-pc](https://github.com/saulob/odin-sphere-leifthrasir-pc)
  — v0.3.0 (Nov 2026), active, 223★, same HLE approach as OpenCrown for Dragon's Crown.
  No start from zero was needed; its gap is exactly **macOS**, the piece we know how to build.
- **License reality**: upstream is **GPL-2.0-or-later**, so this fork must stay GPL-2.0-or-later.
  (An MIT license was the original intent and is impossible for a derivative of a GPL project.)
  Nezara/OpenCrown-PC has **no license at all**, so its code is reference-only unless Nezara
  grants permission; opencrown-mac's own `recomp/` is MIT.
- **Shared engine knowledge**: Vanillaware's asset formats (FTEX/FMBS/CRI) and PS4 HLE patterns
  carry over from Dragon's Crown — reused as *knowledge*, not as code.

## Reusable from opencrown-mac

What our own opencrown-mac project contributes to this one, license by license:

- **`linux-port/recomp/` — the static x86-64 → arm64 recompiler (MIT, written in our fork).**
  Generic for any PS4 PIE eboot; differential-tested. It is the backbone of Phase 8 and it is
  MIT, so it can ship inside this GPL-2.0-or-later repository without any conflict.
- **Packaging scripts and tests (MIT)**: `play-mac.sh`, `make-app-mac.sh`, `t7_compare.py` —
  templates for the macOS app bundle and verification.
- **Experience (no license needed)**: AppleClang/CMake on arm64, Mach-O gotchas, eboot
  first-boot diagnostics workflow, diff-test methodology, notarization lessons.
- **Not reusable without a new permission from Nezara**: OpenCrown's loader/HLE/renderer code
  (`NOTICE.md:7` — the current permission only covers the macOS release of OpenCrown itself).
  Not needed either: the fork already ships saulob's own GPL loader/HLE for this game.

## Roadmap

Phase detail and acceptance criteria live in [`odd/tasks/odin-sphere-mac.md`](odd/tasks/odin-sphere-mac.md).

> **Order note (D6, 2026-11-24):** native arm64 is primary — **Phase 8 (static recomp) now runs
> before Phase 4**; the x86_64/Rosetta build is an optional differential oracle, not a deliverable.

- [x] **Phase 0 — Foundation.** Folder, repository, research, this roadmap, GPL-2.0 license. (T1)
- [x] **Phase 1 — Upstream import.** Bring `saulob/odin-sphere-leifthrasir-pc` history into this
      repo, map the tree (loader, runtime, `gpu/shadps4`, launcher), record the baseline. (T2)
      → baseline recorded in `docs/UPSTREAM-BASELINE.md`
- [ ] **Phase 2 — Toolchain baseline (native arm64).** CMake + AppleClang building the port as
      Mach-O **arm64** on Apple Silicon against brew's arm64 dependencies; launcher and tools build
      and link; document the build in `docs/`. (T3, D6)
- [ ] **Phase 3 — Graphics decision.** Spike MoltenVK (Vulkan 1.3) vs a Metal path for the
      shadPS4-derived video core; write the ADR; pick one (valid for both stages). (T4)
- [ ] **Phase 4 — Loader/HLE on macOS (native arm64).** Platform shims, guest entry through the
      recompiled eboot (Phase 8, moved before this phase), and first boot of the user's decrypted
      dump up to the diagnostics log (no game files in the repo). (T5, D6)
- [ ] **Phase 5 — Systems parity.** Input (DualSense/DualShock + keyboard), audio, saves under
      `~/Library/Application Support`. (T6)
- [ ] **Phase 6 — Playable (native arm64).** Verified playthrough on Apple Silicon with the
      user's own dump; the x86_64/Rosetta build serves as optional differential reference. (T7, D6)
- [ ] **Phase 7 — Packaging (native arm64).** `.app` bundle arm64, launcher UX, DMG, install-from-PKG
      docs, distribution. (T8, D6)
- [ ] **Phase 8 — Static recompilation of the guest (MOVED: runs before Phase 4).** eboot x86-64 →
      C++ with our MIT recompiler from opencrown-mac, bridged to saulob's runtime,
      differential-checked against the Rosetta reference build — the native path, since Rosetta 2's
      full support ends with macOS 27. (T10, D6)
- [ ] **Phase 9 — Upstream sync.** Keep merging saulob's releases; contribute macOS fixes upstream
      where accepted. (T9, continuous)

## Working rules

- **Steps by steps**: one phase at a time, verified before moving on.
- **No game files, ever** — dumps and saves stay on the user's machine.
- **License**: GPL-2.0-or-later for the port's own code, inherited from upstream.
- Feature tracking: `odd/tasks/odin-sphere-mac.md` + visible task list in sessions.

## Credits

- [saulob/odin-sphere-leifthrasir-pc](https://github.com/saulob/odin-sphere-leifthrasir-pc) — the PC port this is forked from (GPL-2.0-or-later).
- [shadPS4](https://github.com/shadps4-emu/shadPS4) — renderer it derives from (own license, see upstream notices).
- [TRG Launcher](https://github.com/TekRantGaming/trg-launcher) — launcher interface (MIT).
- OpenCrown PC by Nezara — architectural reference for the HLE approach (no license; not copied).

## License

[GPL-2.0-or-later](LICENSE). Third-party components retain their respective licenses; see the
upstream `packaging/licenses/THIRD-PARTY-LICENSES.txt` once Phase 1 lands. Game code and assets
are not covered by this license.
