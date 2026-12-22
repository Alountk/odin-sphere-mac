# RecompLauncher support for the macOS port
Objective: the macOS app can be listed on RecompLauncher and installed, run and updated by it, keeping its own launcher and updater for everyone else.
Branch: feat/recomplauncher. Delivery: ask-on-risk, separate commits (code, json, packaging, badge). Runner: cmake targets osl-*-tests.

## Specs
- S1 `RECOMPLAUNCHER_DATA` (non-empty) is the one data folder (game, user, logs); `OSL_PORTABLE_DIR` still wins; without it nothing changes.
- S2 With `RECOMPLAUNCHER=1` (exactly "1") the app never checks for updates and never offers to install one; a line says "RecompLauncher keeps this up to date." Without it the updater is as before.
- S3 `--game=<pkg>` (and `--update=<pkg>`) install the player's PS4 package(s) when the game is not installed yet (or another build), with the launcher's own progress, then play; an empty value exits with a clear error and nothing is inspected; nothing is remembered; without them the program behaves as before.
- S4 `recomplauncher.json` at the repo root: inputs (game pkg, update pkg), start args, saves, folders, actions, exit codes, system requirements the README already states; validated against the schema.
- S5 Every release carries `Odin-Sphere-Leifthrasir-<version>-macos-arm64.zip` (the `.app` and `recomplauncher.json` at the top, no `._*` entries) next to the dmg; the in-app updater keeps using the dmg.
- S6 README badge "Get it on RecompLauncher".
- S7 Out of scope: the submission form, art and screenshots (the user's), RetroAchievements, dumps (no invented checksums).

## Tasks
- T1 S1 inline: RECOMPLAUNCHER_DATA in PortableRoot + test. pending
- T2 S2 inline: update check/offer off under RECOMPLAUNCHER=1 + line + test. pending
- T3 S3 inline: --game/--update install at start + tests. pending
- T4 S4 inline: recomplauncher.json + validate. pending
- T5 S5 inline: package-macos.sh --zip + release notes. pending
- T6 S6 inline: README badge. pending

## Log
- L1 2026-12-22 user: "antes de subir version o cuando vayamos a subir la version hay que preparar el repo para recomplauncher para todo lo que se necesite y poder distribuirlo, con las compatibilidades del launcher."
