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
tools/package-macos.sh --icd-dir build/kosmickrisp --dmg   # dist/*.app and *.dmg
```

The recompiled game modules are generated from your own dump with `build/recomp/dcp_recompile`
(see `odd/HANDOFF.md`); they are never committed.

## Licenses

See `THIRD-PARTY-NOTICES-MACOS.md` (also inside the app bundle, in `Contents/Resources`).
