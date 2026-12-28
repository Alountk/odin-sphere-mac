# Merge upstream v0.4.0

Branch `feat/upstream-v0.4.0` (main stays untouched). Upstream: saulob/odin-sphere-leifthrasir-pc v0.4.0 (11 commits). Engram mirror: odd/upstream-v0.4.0/tasks.

## Specs
- S1: bring the upstream changes into the macOS port without breaking `main`.
- S2: the macOS build compiles and the macOS tests keep their previous results.
- S3: saves and the new controller remapping are checked in the game before this reaches `main`.
- S4: title menu Exit Game closes the translated macOS game, in Refined and Classic (the user asked to fix it before the branch is pushed).
- S5: fix before push the code-review findings the user accepted ("si, arréglalos"): Evade on the face buttons in the translated game, detecting a second running copy on macOS, and running the new tests in build-macos.sh.

## Tasks
- T1 (S1) inline, done: merge `upstream/main`, 11 conflicts resolved. README and .recomp.json keep the macOS version.
- T2 (S2) inline, done: build and tests.
- T3 (S3) inline, done: the user checked saves page, remapping and window size in game.
- T5 (S4) inline, done: byte patches and site hooks for the title menu in the translated game.
- T4 inline, done: README mention of the Saves page and controller bindings.
- T6 (S5) inline, done: translator byte patch for Evade, libproc process check, test list.

## Log
- L1: "revisa el repositorio principal y mira si tiene cambios que nos tenemos que traer" / "mientras no rompamos la rama principal me parece bien".
- L2 (2026-12-28): saves backed up to dist/save-backup-2026-12-28 before the merge.
- L3: macOS fixes needed: Metal surface cast (Homebrew vulkan-headers 1.4.370), shop memory read through mach, field order in GameBuild, one size_t in button_remap_tests, two source checks in game_tests.
- L4: not run on macOS: key-door tests (Linux/Windows x86 code); runtime tests do not build (files untouched by the merge). Failing: shop tests (2), ui-text tests (2 checks: texts without pt-BR).
- L5: review granted by the user, but native START stopped with lens_context_budget_exceeded (135 files, 15741 lines): no review was run for this merge.
- L6 (2026-12-28, in-game check): "el window size no funciona, creo que esto lo tocamos, no? tanto el controls y la pagina de save funciona benne. El salir se va a la version clasica y cuando le das a salir en la version clasica te devuelve a la nueva." Saves and controls pass. Exit Game: not caused by the merge; `apply_title_menu_exit` patches the x86 image, which the translated game never runs (also true on main, see macos-launcher-findings F11), while the log still says "installed". Window size: symptom to be clarified.
- L7 (2026-12-28): T5 tests osl-title-exit-hook-tests 27/0, osl-tests 8624/0. Tests and code were written in one step, so no RED run was observed.
- L8 (2026-12-28): the user on the in-game check of both title menus: "si, todo perfecto". The window size report was the render resolution counter, not the window.
- L9 (2026-12-28): review assess of 46e5f81 (base 8e17ba7): medium, under budget, no review due.
- L10 (2026-12-28): /code-review findings. RED seen for both new tests, then GREEN: osl-other-process-tests 5/0, osl-tests 8624/0, launcher-frame 431/0. `osl-tests --controls` still fails on macOS where it runs x86 code. The user on Evade in game: "funciona". Not fixed: Finder ZIP import and save mount error findings (minor).
