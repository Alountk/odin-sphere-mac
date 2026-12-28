<h1 align="center">Odin Sphere Leifthrasir — macOS</h1>

<p align="center"><i>Vanillaware's PS4 action RPG, running natively on Apple Silicon</i></p>

<p align="center">
  <img src="docs/img/launcher.jpg" alt="The launcher, on its Play page" width="100%">
</p>

<p align="center">
  <img alt="Platform" src="https://img.shields.io/badge/platform-macOS%2026%2B%20%7C%20Apple%20Silicon-3a5a8a">
  <img alt="Requires your own copy" src="https://img.shields.io/badge/requires-your%20own%20PS4%20package-8a3a4a">
  <img alt="License" src="https://img.shields.io/badge/license-GPL--2.0--or--later-3a8a5a">
</p>

<p align="center">
  <b><a href="#getting-started">Getting started</a></b> ·
  <a href="#your-package">Your package</a> ·
  <a href="#the-launcher">Launcher</a> ·
  <a href="#saves-and-settings">Saves</a> ·
  <a href="#how-it-works">How it works</a> ·
  <a href="#status">Status</a> ·
  <a href="#building-from-source">Building</a> ·
  <a href="#faq">FAQ</a>
</p>

<p align="center">
  <a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>
</p>

> [!NOTE]
> **macOS port.** This repository is a fork of [saulob/odin-sphere-leifthrasir-pc](https://github.com/saulob/odin-sphere-leifthrasir-pc), the PC port by saulob. It adds a **native arm64 build for Apple Silicon**, the Vulkan-on-Metal graphics path and the macOS packaging. Most of the features below are saulob's. See **[docs/MACOS.md](docs/MACOS.md)** for the macOS notes.

---

**Odin Sphere Leifthrasir** is Vanillaware's 2016 remake of the PlayStation 2 classic. This project lets you play the **PS4 version** on a Mac with Apple Silicon, from your own copy of the game. It is a native port, not an emulator: the game's own code is translated ahead of time to arm64 and runs directly on your CPU, while the port provides the PS4 system libraries, the renderer, input, saves and the launcher.

This is a hobby project, made with AI assistance ([details below](#made-with-ai-assistance-)). It isn't affiliated with or endorsed by Vanillaware, Atlus, Sega or Sony.

> [!IMPORTANT]
> **No game files are included, and none will ever be.** You need your own legally obtained Odin Sphere Leifthrasir PS4 package. See [Your package](#your-package).

## Support the people who made it

Odin Sphere Leifthrasir is the work of a small studio. If you enjoy it here, please make sure they get paid for it: buy the game, and look at what [Vanillaware](https://www.vanillaware.co.jp/) is making next.

## Made with AI assistance 🤖

> [!IMPORTANT]
> **The macOS port was built with help from AI.** Much of the code and the reverse-engineering behind it (the static recompiler adaptations, the macOS runtime and graphics work, the packaging) was written by **Claude**, Anthropic's AI model, under the direction of the project's owner, who set the goals, decided what went in, and tested every build by playing it. The full source is public. The PC port it is based on is saulob's work.

## Features

- 🍎 **Native on Apple Silicon.** The game's x86-64 code is recompiled to arm64 before it runs. No Rosetta 2, no Wine, no emulator.
- 🎨 **Vulkan on Metal.** The renderer (derived from [shadPS4](https://github.com/shadps4-emu/shadPS4)) runs on **KosmicKrisp**, the Mesa Vulkan driver for Metal, which ships inside the app. Nothing to install.
- 📦 **One app.** A signed `.app` in a disk image, with every library inside. It never writes to itself: game, saves and settings live in `~/Library/Application Support`.
- 🪟 **TRG launcher** that installs the game from your own `.pkg`, with **Reinstall game…** to repair it.
- 🖥️ **Display:** windowed and borderless fullscreen (**F11**), window size and monitor, aspect ratios (16:9 Original, 16:10, 21:9, 32:9, 4:3, 5:4), VSync and presentation (letterbox or stretch), FSR 1 upscaling and RCAS sharpening.
- 🎞️ **Graphics:** render resolution from 480p to 4K, SMAA anti-aliasing, anisotropic filtering up to 16x, a frame-rate setting up to 240 FPS or unlimited.
- 🎮 **Gameplay options:** skip intro, unlock the Bookshelf, native cheats (Max Gold/Phozon gain, No AP consumption, Infinite PP/POW/Health/Arrows, experience multiplier) with an in-game **F10** menu.
- 🌍 **Languages:** the game's own, plus an original **Portuguese (Brazil)** translation with redrawn art.
- 🏆 **Local PS4 trophies**, offline, on the launcher's Trophies page.
- 🩺 **Diagnostics:** one log per run, a crash report section, and a Bug Report page that previews exactly what would be sent.

> [!NOTE]
> The options above come from the PC port. The macOS build has been verified for the launcher, installing from a `.pkg`, and playing (see [Status](#status)); the individual options and the gamepad layer have not all been tested on a Mac yet.

## What differs from the PC port

| | PC port (saulob) | macOS port |
|---|---|---|
| **Game code** | Runs the game's x86-64 code directly | Translates and compiles your own copy to arm64 on the first **Play** |
| **Graphics** | Vulkan | Vulkan on Metal, through KosmicKrisp |
| **Editions** | More regions and their updates | USA `CUSA05083` 1.00 and Europe `CUSA05262` 1.00 and 1.01 only |
| **Updates** | One click, from the launcher (Windows ZIP, Linux AppImage) | One click too: the launcher takes the new disk image from this repository's [releases](https://github.com/Alountk/odin-sphere-mac/releases) and replaces the app ([details](#updating-the-app)) |
| **Game's English text** | Part of the source and the build | Not included: the supported editions use their own |

Added in the macOS launcher:

- **Choose where the game is installed** (**Install location** on the Play page).
- **Preparing the game:** while your Mac builds it, the Play button reads `PREPARING...` and the footer says it only happens the first time.

## Screenshots

<table>
  <tr>
    <td width="50%"><img src="docs/img/game-attic.jpg" alt="The attic at the start of the game"></td>
    <td width="50%"><img src="docs/img/launcher.jpg" alt="The launcher's Play page"></td>
  </tr>
  <tr>
    <td align="center"><sub>The attic, running on an M2 Pro at 60 FPS</sub></td>
    <td align="center"><sub>The launcher, before the game is installed</sub></td>
  </tr>
</table>

<sub>The game screenshot is from a personal copy. The game art belongs to Vanillaware / Atlus / Sega.</sub>

## Requirements

| | |
|---|---|
| **Mac** | Apple Silicon (M1 or newer) |
| **macOS** | 26 (Tahoe) or newer. The graphics driver is built on Metal 4. |
| **Disk** | About 4 GB free for the installed game, plus about 1 GB for the translated game |
| **Tools** | The Xcode command line tools (`xcode-select --install`), used once to compile your copy of the game. No Homebrew or CMake. |
| **Game** | Your own legally obtained Odin Sphere Leifthrasir PS4 package (`.pkg`), USA `CUSA05083` version 1.00, or Europe `CUSA05262` version 1.00 or 1.01 |

## Your package

The launcher installs the game from a **decrypted PS4 `.pkg`** that you own. It reads the package, checks it, and unpacks it into the game folder. The `.pkg` itself is only read, and you can delete it afterwards.

**Only USA `CUSA05083` version 1.00 and Europe `CUSA05262` versions 1.00 and 1.01 run on macOS.** For Europe 1.01, install the 1.00 package first and then the update package: press **Reinstall game…** and choose the update package. Your saves and settings are kept, and the next **Play** builds the 1.01 files once. The app does not execute the x86-64 code of the installed game: the first time you press Play, your Mac translates your copy to arm64 and compiles it (a few minutes, once; it needs the Xcode command line tools, `xcode-select --install`). The translation is made from your own `eboot.bin`, so only the editions the translator has been tried on are accepted. Another edition or version has a different `eboot.bin`, so the launcher refuses to install it. The PC port this project is based on supports more editions; that support does not carry over to this app.

The launcher checks the package before unpacking anything, and the `eboot.bin` hash before installing the result.

> [!WARNING]
> **A package encrypted for a PS4 console can't be unpacked**, here or on a PC. The port doesn't decrypt anything and doesn't download the game.

**Verified on macOS so far:** USA `CUSA05083` 1.00, played in game, including loading an existing save; Europe `CUSA05262` 1.00 and the 1.01 update over it, played in game, saved and loaded again.

## Getting started

1. **Download** `Odin-Sphere-Leifthrasir-macOS-arm64-<version>.dmg` from the [latest release](https://github.com/Alountk/odin-sphere-mac/releases/latest) and open it.
2. **Drag** *Odin Sphere Leifthrasir* to **Applications**.
3. **Open it.** The app is signed ad hoc, not with an Apple Developer ID (this is a free project), so macOS blocks it the first time. Try to open it, then go to **System Settings → Privacy & Security** and press **Open Anyway**. You only do this once.
4. On the **Play** page press **Install game…** and choose your `.pkg`. Wait for **Ready to play** (about 3.3 GB are unpacked).
5. Press **PLAY**. 🎉

Keyboard in the launcher: **Enter** plays, **Cmd+S** saves the settings, **Cmd+Q** quits.

When you close the game, the launcher opens again after a few seconds, so you can change a setting and play again. To quit for good, quit the launcher. If you turned **Show this launcher** off, it does not come back.

### Updating the app

The launcher checks this repository's [latest release](https://github.com/Alountk/odin-sphere-mac/releases/latest) when it starts. If there is a newer one, a banner offers **UPDATE NOW**: it downloads the disk image, checks it against the SHA-256 published by GitHub (or the `.sha256` file next to it), replaces the app and reopens it with the launcher shown. Your game, saves and settings live outside the app and are not touched.

- It only replaces an app that is in a folder you can write to (**Applications** on most Macs). Otherwise the banner says so, and you can still download the disk image yourself.
- It refuses a disk image that does not hold exactly one app with the same bundle identifier and a valid code signature, and leaves the installed app as it was.
- The first update needs the disk image by hand: versions up to 0.3.4 do not have the updater.

## The launcher

- **Play:** install or reinstall the game, the **Ready to play** status, **Show this launcher**.
- **Saves:** import a decrypted PS4 save, back up and restore, and export a copy to a folder you choose. Backups go to `user/save_backups` and are never deleted on their own.
- **Display:** display mode, window size, monitor, aspect ratio, graphics card, VSync, presentation, FSR 1 and RCAS.
- **Graphics:** render resolution, SMAA, anisotropic filtering.
- **Gameplay:** Menu & Subtitles language, Skip intro, Unlock Bookshelf, frame rate, the in-game frame counter.
- **Cheats:** optional modifiers, all off by default. **F10** opens the in-game menu; it changes them for the current session only.
- **Controls:** controller prompts (PlayStation or Xbox), controller and keyboard bindings, each with **Reset to defaults**. The game's button prompts follow your controller bindings.
- **Trophies:** your local PS4 trophy progress.
- **Bug Report:** preview a privacy-filtered report of the last run and save it as a text file, or open this repository's issue tracker.
- **About:** versions, folders, **Reset all settings**, and diagnostics.

Hold **Shift** while starting to bring the launcher back after turning **Show this launcher** off, or start the program with `--launcher`.

Render resolution and aspect ratio change the game's internal render targets. Only **16:9 Original** is undistorted: the 2D scene is laid out for 16:9, so wider ratios stretch it and narrower ones squeeze it. See [docs/GRAPHICS.md](docs/GRAPHICS.md).

## Saves and settings

Everything lives in `~/Library/Application Support/Odin Sphere Leifthrasir/`, outside the app, so updating or deleting the app doesn't touch it:

| Folder | Contents |
|---|---|
| `user/osl.ini` | Launcher and game settings |
| `user/savedata/` | Your saves |
| `user/save_backups/` | Backups made from the Saves page |
| `user/trophy/` | Trophy progress and the list unpacked from your game |
| `user/cache/<Title ID>/` | Shader cache, so later starts load faster |
| `logs/` | One log per run; the newest 50 are kept |
| `game/` | The installed game, unpacked from your own package |

To keep everything somewhere else (for example an external drive), start the program with `OSL_PORTABLE_DIR=/some/folder`.

## How it works

The PS4's processor and a PC's share an instruction set (x86-64), so on a PC the game's machine code can run as it is. An Apple Silicon Mac is different: its processor is arm64. Rosetta 2 could translate the code on the fly, but Apple is phasing it out (full support ends with macOS 27), so this port translates the game **ahead of time** instead.

1. **Static recompilation.** A recompiler (`recomp/`, MIT, shared with [opencrown-mac](https://github.com/Alountk/OpenCrown-MAC)) reads the game's own executable and the system libraries it uses, and generates arm64 code for them. It runs on your own copy, on your machine: the app carries the recompiler, not its output, and the first Play translates and compiles the game into your data folder. The result is never distributed, and a distributed build is checked to hold none of it (`tools/check-bundle-no-game-code.sh`).
2. **The loader and the PS4 libraries.** The recompiled game runs inside saulob's loader. Whenever it asks the "PS4" for something (open a file, play a sound, read the pad, save, draw a frame), the request goes to the port's own implementation of that library.
3. **The renderer.** The game hands over PS4 GPU command lists. A video core derived from shadPS4 turns them into Vulkan, decoding the PS4's tiled textures and shaders on the way. **KosmicKrisp**, a Mesa driver, runs that Vulkan on Metal.

The differences with the PC port are small and contained: the recompiled code, the memory and page-tracking details of Apple Silicon (16 KiB pages), the Vulkan driver, and the packaging.

## Status

| Area | State |
|---|---|
| Boot, intro, menus, first chapter | ✅ played through on an M2 Pro at 60 FPS |
| Launcher, install from `.pkg` | ✅ |
| `.app` + disk image, self-contained | ✅ (empty-environment launch verified) |
| Later chapters, long sessions | ⚠️ not tested yet |
| Gamepad and audio devices on macOS | ⚠️ not verified |
| Europe edition `CUSA05262` 1.00 and 1.01 | ✅ played, saved and loaded (the app that builds the game on your Mac) |
| Other regions, USA 1.01 and Japan 1.02 | ⛔ not supported on macOS |
| Updating the app from the launcher | ✅ downloads the new disk image and replaces the app (tested on the installed app, updating from 0.3.5 to 0.3.6) |

Known gaps: some rarely used instructions in the game's code are still unsupported by the recompiler, and the fiber switch and host callbacks into guest code have not been exercised. Detailed notes live in [`odd/HANDOFF.md`](odd/HANDOFF.md) and the working log in [`odd/tasks/odin-sphere-mac.md`](odd/tasks/odin-sphere-mac.md).

## Roadmap

1. Other editions and updates (USA 1.01, Japan, Asia): each needs its own try.
2. Check the first start on a clean Mac: no Homebrew, no Xcode command line tools, 8 GB of memory (a macOS virtual machine in UTM can do it). Not urgent.
3. Later chapters and long sessions, gamepad and audio devices on macOS.

## Building from source

You need Xcode with the command line tools and Homebrew. In short:

```sh
tools/build-macos.sh --game-dylib                          # the app to distribute: no game code inside
tools/build-kosmickrisp.sh                                 # the Vulkan driver, built from Mesa
tools/package-macos.sh --build-dir build/cmake/macos-arm64-dylib --icd-dir build/kosmickrisp --dmg   # the .app and the .dmg in dist/
```

The translated game is generated from your own copy (by the app on first Play, or by hand with `dcp_recompile`) and is never committed. Packaging refuses a bundle that holds any of it; `--allow-game-code` packages a build with the game linked in for use on your own Mac only. The full steps are in [docs/BUILD.md](docs/BUILD.md) and [docs/MACOS.md](docs/MACOS.md); the choice of graphics path is explained in [docs/ADR-0001-VULKAN-ON-MACOS.md](docs/ADR-0001-VULKAN-ON-MACOS.md).

## FAQ

**Is this an emulator?** No. The game's code is translated to arm64 and runs natively. The port provides the PS4 system libraries the game calls.

**Does it use Metal?** Indirectly. The renderer speaks Vulkan, and the bundled KosmicKrisp driver turns it into Metal. A native Metal renderer was considered and rejected ([ADR-0001](docs/ADR-0001-VULKAN-ON-MACOS.md)).

**Why does macOS block the app the first time?** It isn't signed with an Apple Developer ID, because this is a free project. Use **Open Anyway** once, as described in [Getting started](#getting-started).

**Do I need Rosetta 2?** No. Nothing in the app runs under Rosetta.

**My package isn't accepted.** The launcher only installs the builds in the table above, from a decrypted package. The log (About → Diagnostics) says why a package was refused.

**Where do I report a problem?** On the launcher's **Bug Report** page, or in this repository's [issues](https://github.com/Alountk/odin-sphere-mac/issues). Please don't send macOS problems to the upstream author.

## Credits

- **[saulob](https://github.com/saulob/odin-sphere-leifthrasir-pc)** — the Odin Sphere Leifthrasir PC port this is forked from: loader, PS4 libraries, launcher integration, cheats, localization (GPL-2.0-or-later).
- **[shadPS4](https://github.com/shadps4-emu/shadPS4)** — the renderer it derives from.
- **[TRG Launcher](https://github.com/TekRantGaming/trg-launcher)** — the launcher interface (MIT).
- **[Mesa](https://www.mesa3d.org/) / KosmicKrisp** — the Vulkan-on-Metal driver (MIT).
- **[opencrown-mac](https://github.com/Alountk/OpenCrown-MAC)** — the static recompiler (MIT) and the approach this port follows.
- OpenCrown PC by Nezara — architectural reference for the HLE approach (no code copied).

Third-party components in the app bundle are listed in [docs/THIRD-PARTY-NOTICES-MACOS.md](docs/THIRD-PARTY-NOTICES-MACOS.md).

## Legal

Odin Sphere Leifthrasir and its assets belong to Vanillaware, Atlus and Sega. This is a fan-made, independent project, not affiliated with or endorsed by them or by Sony. No game files are distributed; you must own the game. The port's own code is [GPL-2.0-or-later](LICENSE), inherited from upstream; third-party components keep their licenses.
