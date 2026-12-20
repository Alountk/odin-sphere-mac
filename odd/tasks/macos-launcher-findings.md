# macOS launcher findings and release plan
Objective: fix what the settings walk-through found, in small versions. Branch per version. Runner: `osl-*` test targets built by `tools/build-macos.sh --game-dylib`.
Status: findings recorded 2026-12-20 on a clean profile with the v0.3.5 app and the Europe 1.01 game. Nothing here is fixed yet.

## Findings
Each one says what was seen and how sure we are.

- F1 The launcher does not come back when the game closes. Cause (read in code, not tested): on macOS the game runs inside the launcher process (`StartGameLibrary`, `launcher/launcher.cpp`), so the process ends with the game.
- F2 Render resolution has no effect. Seen: log says `render target 3840x2160 (4K)` but `VideoOut source 1920x1080`. Likely cause (not proven): `osl_apply_resolution` rewrites x86 code in the loaded image (`src/loader.c`), which the translated arm64 code never runs.
- F3 Anisotropic filtering 16x: applied (log says `texture filtering 16x`), no visible difference in screenshots: the game is 2D. Nothing to fix.
- F4 In borderless fullscreen there is no title bar, so the resolution in the title is not visible. `show_fps` draws an in-game FPS counter (F2 toggles it), confirmed in screenshots. A resolution indicator in fullscreen is missing: part of v0.5.0.
- F5 The window does not ask for high pixel density: on the 5120x2880 display the swapchain is 2560x1440 (`gpu/shim/window.cpp`, no high pixel density property). Deduced from code and log, not tested.
- F6 "Import key file" (trophies) always answers that zenity or kdialog is missing (`launcher/trophy_page.cpp` checks Linux tools). Entering the key by hand works.
- F7 Fixed text "Automatic: Xbox controllers work without setup." (`launcher/launcher.cpp`).
- F8 Assigned buttons are always named in Xbox style (`src/osl_pad.c` label table), whatever the controller is. The assignment itself is correct.
- F9 The Bug report privacy text talks about sending data, but on macOS only GitHub is opened.
- F10 "Send report" is disabled with no clear reason: macOS has no report service on purpose (`launcher/incident_page.cpp`).
- F11 Cheats have no effect (experience multiplier 100x gave normal experience). Same likely cause as F2: `install_cheats` patches x86 code. Skip intro, bookshelf unlock and the title menu exit use the same mechanism and are untested.
- F12 Trophy list needs the user's own PS4 trophy key, which this project does not provide. Idea only: a list of our own (rights of the icons and texts to check first).

Works: language (launcher has only English and Portuguese (Brazil)), VSync and frame limit (120 shown with VSync off), display modes, trophy key entry, GitHub issues link (now this repository), updater.

## Plan
- v0.3.6 launcher text and labels (low risk, no game behaviour): F6, F7, F8, F9, F10, F4 (check `show_fps` first), F3 (check on screen).
- v0.4.0 launcher lifecycle and display: F1 (run the game in a child process and reopen the launcher), F5.
- v0.5.0 patches on translated code: make resolution, cheats and the other patches work on the translated game. Largest item. The cause of F2 and F11 is now proved (see L3); the way to fix it is open (see L4).
- Later: F12, controller handling like OpenCrown.

## Tasks
- T1 v0.3.6 text and label fixes: F6 F7 F8 F9 F10 done and checked on screen by the user (F6: the file chooser opens, importing a real key file not tried; F9 F10: replaced by an "Open a new issue" button that prefills GitHub). F3 and F4 not done
- T2 v0.4.0: F1 launcher returns after the game: done and checked by the user (a watcher shell relaunches the app, src/osl_relaunch.c); F5 pixel density: done and checked (swapchain 5120x2880 on the 5K display); extra: Resolution counter setting next to Frame counter (shows the presented resolution; with render_resolution = 4K it shows 1920x1080, which confirms F2)
- T3 v0.5.0 prove and fix patches on translated code: pending

## Log
- L1 2026-12-20 user: "hagamos el check de los ajustes step by step". Findings F1-F12 came from that session.
- L2 2026-12-20 user: "creo que lo mejor es primero probarlo todo y luego implementar soluciones por steps y versiones."
- L3 2026-12-20 Cause of F2 and F11 proved: the translated library has no patch or hook slots (`nm` on libosl_game.dylib: 0 symbols dcp_patch_* or dcp_site_*, only dcp_register_*). `launcher/game_build.cpp` runs the translator without `--patches` or `--hooks`, and `src/loader.c` keeps writing x86 bytes into the loaded image, which the translated arm64 code never reads. The translator and runtime already support both: `dcp_recompile --patches FILE` (same-length byte patches and `site` hooks) and `rt::set_patch(module, offset, on)`; opencrown-mac passes `--hooks` and `--patches` and calls `set_patch` (play-mac.sh, src/hle/*.cpp).
- L4 2026-12-20 Options for v0.5.0, not decided. A: apply the patches to the eboot before translating and keep one library per setting (simple, but minutes of compiling for each resolution or cheat change). B: translate once with site hooks and have the host fill in the values at run time (no rebuild per setting; each site needs its own handling of the instruction). C: extend the translator so listed immediates are read from a host variable (one library; fits the resolution sites, which only change an immediate). Cheats and skip intro would use `set_patch` and site hooks as opencrown-mac does. First step whichever is chosen: one resolution site end to end, checked with the Resolution counter.
