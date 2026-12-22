# macOS (Apple Silicon)

This port runs Odin Sphere Leifthrasir natively on Apple Silicon. The game's x86-64 code is
recompiled ahead of time to arm64; graphics go through Vulkan on Metal (KosmicKrisp).

## Requirements

- A Mac with Apple Silicon and macOS 26 or newer (KosmicKrisp is built on Metal 4).
- Your own legally obtained game package (`.pkg`) for a supported build; no game files are included.

## Install

1. Open the disk image and drag **Odin Sphere Leifthrasir** to Applications.
2. The app is signed ad hoc and not notarized, so macOS blocks it the first time. Try to open it,
   then go to System Settings > Privacy & Security and press **Open Anyway**.
3. In the launcher press **Install game...** and choose your `.pkg`. About 3.3 GB are unpacked
   into the game folder next to your settings; saves and settings survive a reinstall.
4. Press **Play**.

Keyboard: Enter plays, Cmd+S saves the settings, Cmd+Q quits.

## Build from source

```sh
tools/build-macos.sh                 # the app (build/cmake/macos-arm64)
tools/build-kosmickrisp.sh           # the Vulkan driver, from Mesa (needs meson, llvm, libclc, ...)
tools/build-macos.sh --game-dylib    # the app to distribute: the game is built on the player's Mac
tools/package-macos.sh --build-dir build/cmake/macos-arm64-dylib --icd-dir build/kosmickrisp --dmg   # dist/*.app and *.dmg
```

The recompiled game is generated from your own copy and is never committed or distributed. A build made with
`--game-dylib` carries only the recompiler (`Contents/Helpers/dcp_recompile`): the first Play translates and compiles the
game on the player's Mac into their data folder. `tools/package-macos.sh` runs `tools/check-bundle-no-game-code.sh` and
refuses a bundle that holds translated code (`--allow-game-code` is for local use and cannot make a disk image).

## The launcher after the game

The game runs inside the launcher's process, so closing it ends the process. When Play was pressed in the launcher window,
`src/osl_relaunch.c` starts a background shell that waits for that process to end and runs the app again with `--launcher`
(not when **Show this launcher** is off). Set `OSL_NO_RELAUNCH=1` to turn it off, for example in scripts that start the
app and expect it to end with the game.

## Releasing

`tools/package-macos.sh --dmg` writes `Odin-Sphere-Leifthrasir-macOS-arm64-v<version>.dmg` and `…-v<version>.sha256` in
`dist/`. Publish the disk image as a release asset (tag `v<version>`, a normal release, not a draft or pre-release): the
launcher's self-update (`launcher/updater/app_bundle.cpp`) reads `releases/latest` of this repository, looks for the
asset with exactly that name and trusts the SHA-256 GitHub shows for it, or the `.sha256` asset if there is one. A release
without either is never installed. To try it without a newer release, run the app with `ODIN_UPDATE_TEST=1
ODIN_UPDATE_TEST_CURRENT_VERSION=0.0.1` (use a copy of the app: it replaces the bundle it runs from).

### RecompLauncher

[RecompLauncher](https://recomplauncher.com) installs releases from GitHub and starts the app with its own files, so each
release also carries a zip: `tools/package-macos.sh --dmg --zip` writes
`Odin-Sphere-Leifthrasir-<version>-macos-arm64.zip`, with the `.app` and `recomplauncher.json` at the top and no
AppleDouble (`._*`) entries. Attach both the disk image and the zip to the release: the in-app update still reads the
disk image, and RecompLauncher prefers the zip. Keep `recomplauncher.json` valid against
`https://recomplauncher.com/schema/recomplauncher.json` and its paths equal to where the app writes.

Under RecompLauncher the app starts with `RECOMPLAUNCHER=1` and `RECOMPLAUNCHER_DATA=<folder>`:

- `RECOMPLAUNCHER_DATA` is the portable folder (game, user, logs), as `OSL_PORTABLE_DIR` is (which wins if both are set).
  A game folder saved in `osl.ini` is ignored, and the launcher does not offer another install location.
- No update check and no update offer: RecompLauncher keeps the app up to date. The launcher does not come back after the
  game ends, so the session ends with the game.
- `--game=<package.pkg>` and `--update=<package.pkg>` install the player's package(s) when no game is installed yet
  (1.00 first, then the update), with the launcher's progress. An installed game is never changed by them, and an empty
  value stops with exit code 3. Without these options and variables nothing changes.

## Licenses

See `THIRD-PARTY-NOTICES-MACOS.md` (also inside the app bundle, in `Contents/Resources`).
