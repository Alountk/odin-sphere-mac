# RecompLauncher support for the macOS port
Objective: the macOS app can be listed on RecompLauncher and installed, run and updated by it, keeping its own launcher and updater for everyone else.
Branch: feat/recomplauncher. Delivery: ask-on-risk, separate commits (code, json, packaging, badge). Runner: cmake targets osl-*-tests.

## Specs
- S1 `RECOMPLAUNCHER_DATA` (non-empty) is the one data folder (game, user, logs); `OSL_PORTABLE_DIR` still wins; without it nothing changes.
- S2 With `RECOMPLAUNCHER=1` (exactly "1") the app never checks for updates and never offers to install one; a line says "RecompLauncher keeps this up to date." Without it the updater is as before.
- S3 `--game=<pkg>` (and `--update=<pkg>`) install the player's PS4 package(s) only when no game is installed (an installed game is changed by Reinstall game..., never by an argument), with the launcher's own progress, then play; an empty value exits with a clear error and nothing is inspected; nothing is remembered; without them the program behaves as before.
- S4 `recomplauncher.json` at the repo root: inputs (game pkg, update pkg), start args, saves, folders, actions, exit codes, system requirements the README already states; validated against the schema.
- S5 Every release carries `Odin-Sphere-Leifthrasir-<version>-macos-arm64.zip` (the `.app` and `recomplauncher.json` at the top, no `._*` entries) next to the dmg; the in-app updater keeps using the dmg.
- S6 README badge "Get it on RecompLauncher".
- S7 Out of scope: the submission form, art and screenshots (the user's), RetroAchievements, dumps (no invented checksums).

## Tasks
- T1 S1 inline: RECOMPLAUNCHER_DATA in PortableRoot + test. done (osl-tests 8475)
- T2 S2 inline: update check/offer off under RECOMPLAUNCHER=1 + line + test; the relaunch of the launcher after the game is off too. done
- T3 S3 inline: --game/--update install at start + tests. done: real run with RECOMPLAUNCHER_DATA on the user's 1.00 and 1.01 packages installed both in the data folder, a second start installed nothing, no Updater lines
- T4 S4 inline: recomplauncher.json + validate. done (schema 0 errors)
- T5 S5 inline: package-macos.sh --zip + release notes. done (zip top level = .app + json, 0 ._ entries, signature verifies, json identical)
- T6 S6 inline: README badge + docs/MACOS.md. done (the project is not in the catalog yet: badge links recomplauncher.com)

## Log
- L1 2026-12-22 user: "antes de subir version o cuando vayamos a subir la version hay que preparar el repo para recomplauncher para todo lo que se necesite y poder distribuirlo, con las compatibilidades del launcher."
- L2 2026-12-22 decision (assistant, from the code): --game/--update only install when no game is installed, because checking a 4 GB package on every start would be slow; the relaunch of the launcher after the game is off under RECOMPLAUNCHER=1 because it would outlive the session.
- L3 2026-12-22 found while tracing writes: the guest memory file went to TMPDIR; under RECOMPLAUNCHER_DATA it goes to {data}/cache. Real run from an empty data folder (install 1.00+1.01, translate, Play with Vulkan) kept everything inside it.
