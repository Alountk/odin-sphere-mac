# macOS launcher self-update (dmg)
Objective: the launcher updates the app itself from this fork's GitHub releases, so players need not download the dmg by hand.
Branch: feat/macos-updater. Delivery: ask-on-risk. Runner: `tools/build-macos.sh --game-dylib --test` (osl-update-tests, osl-update-network-tests).

## Specs
- S1: "tenemos actualizador en el launcher? para no tener que descargar siempre el dmg?" On macOS the launcher checks `Alountk/odin-sphere-mac` releases (not saulob's) and shows the existing update banner.
- S2: It downloads `Odin-Sphere-Leifthrasir-macOS-arm64-v<version>.dmg` and verifies its SHA-256 (GitHub asset digest or a `.sha256` asset) before touching the installed app. No trusted hash, no install.
- S3: It replaces the running `.app` with the one inside the dmg and restarts. If anything fails the old app is put back. Saves and settings live outside the app and are untouched.
- S4: When it cannot install (not running from a `.app`, folder not writable, dmg holds no valid app) it shows a reason and does not change anything. (assumption: the new app must have the same bundle identifier and pass `codesign --verify --deep`.)
- S5: `tools/package-macos.sh --dmg` also writes `<dmg name without .dmg>.sha256`.
- S6: README and docs say it exists; new launcher strings have pt-BR rows.

## Tasks
- T1 (S5): package-macos.sh writes the .sha256. inline. done: .sha256 written (observed in package run)
- T2 (S1,S4): macOS config: URLs, asset names, bundle path, current exe path and args (no /proc). inline. done: osl-update-tests 456 checks, 0 failures
- T3 (S2,S3,S4): kDmg install: attach, validate, swap, relaunch, rollback. inline. done: real signed fake app + dmg tests incl. rollback
- T4 (S1): enable the check on macOS in the launcher, strings and pt-BR. inline. done: check enabled, pt-BR rows
- T5 (S6): docs and README. inline. done: README "Updating the app", docs/MACOS.md "Releasing"
- T6: end-to-end on a scratch copy against the real v0.3.4 release, then an independent verifier (Risk items 2 and 5). done: user click-through worked; independent review found no blockers

## Log
- L1 (2026-12-17, user): "no se si lo tiene implementado en el launcher, pero tenemos actualizador en el launcher? para no tener que descargar siempre el dmg?" then "hazlo" after: "Es un cambio de tamaño medio. ¿Quieres que lo implemente?"
- L2: Mapping by read-only explorer: kinds are kZip/kAppImage; macOS falls into the AppImage `#else` with install unsupported; launcher.cpp:398 skips the check with `#ifndef __APPLE__`; `CurrentExecutablePath`/`CurrentProcessArguments` read /proc (Linux only); controller download+hash+URL policy are generic; `ApplyAppImageUpdate` is the model (temp, rehash, backup, rename, posix_spawn, rollback).
- L3: Checks: osl-update-tests 456/0, osl-update-network-tests 184/0, osl-tests 8298/0, osl-text-tests 2263/0; osl-ui-text-tests same 2 failures as before the change. `build-macos.sh --test` cannot finish (tests/runtime_sync_tests.c needs malloc.h, unrelated). Launched scratch copy reports 0.3.3 and sees real v0.3.4 as available; click-through pending.
- L4 (2026-12-17): First click-through failed twice: the new app started and died. Cause (diagnostic exit status 141 = SIGPIPE): it inherited the old launcher's stdout, a pipe to its log. Fix: restart waits for the old process and detaches stdin/stdout/stderr (`StartAfterExit`); a test pins the stdout target. After the fix the user confirmed it works; on disk: exe hash changed to the release build, new process alive, signature valid, no leftover mount or workspace.
- L5: Independent review (Risk items 2 and 5): no blockers. Fixed: program name "."/".." refused; failed restore reports the backup path. Left as advisories: backup is deleted right after the restart is spawned (a new app that crashes at start leaves no previous version); no startup recovery for an orphan `.backup` if the process dies between the two renames; trust is the release SHA-256 + same bundle id + valid (ad hoc) signature, same model as the Windows/Linux updater; ODIN_UPDATE_TEST* honored in release builds when ODIN_UPDATE_TEST=1 (pre-existing). One unreproduced failed check in 7 runs by the reviewer (hdiutil in test setup suspected); 6 further runs passed.
