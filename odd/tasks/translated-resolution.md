# Render resolution in the translated game (macOS)
Objective: the render resolution chosen in the launcher takes effect in the translated game. Branch: feat/translated-resolution. Delivery: ask-on-risk, one PR per slice. Runner: `osl-tests` and `osl-update-tests` from `tools/build-macos.sh --game-dylib`, plus the translator tests in `recomp/tests`.

## Specs
- S1 "como resolucion pone 1920x1080 y no se porque no cambia": with `render_resolution = 4K` in osl.ini, the Resolution counter shows 3840x2160 (today it shows 1920x1080 while the log says `render target 3840x2160`).
- S2 One translated library serves every resolution: no retranslation when the player changes the setting. Assumption: the first Play after the app update translates once more (the old library has no hook slots).
- S3 Behaviour with the native 1080p resolution does not change, and a game build the translator was not told about keeps working as before.
- S4 How: the translator already supports `site <offset> <expected bytes> skip` hooks and `set_site_hook`; no translator change. The launcher writes the site list for the build's resolution sites and passes `--patches`; the loader sets one hook per site that puts the chosen value in the destination register or memory.
- S5 Out of scope for this feature: the snapshot scale site (`osl_apply_snapshot_scale`, rewritten code, not a constant), cheats, skip intro, bookshelf unlock, title menu exit.

## Tasks
- T1 S4: site list text for a build's resolution sites (pure function with tests). Inline. done: cc9c577, osl-tests 8372 checks
- T2 S2 S3: `--patches` passed to the translator for the eboot, and the site list in the library cache key. Inline. done: osl-game-library-tests 75 checks; the real translator accepted all 17 sites of Europe 1.01 and made 17 slots
- T3 S4: the value a site takes for a resolution, and the hook that applies it to the guest registers or memory (`osl_site_prepare`/`osl_site_execute`, values shared with osl_apply_resolution, tested on a fake register file; every site of every build decodes). Inline. done, osl-tests 8468 checks
- T4 S1 S3: `recomp_apply_resolution` installs the hooks after `recomp_prepare` (arm64 path of src/loader.c). Inline. done (compiles; behaviour is checked in T5)
- T5 S1: check by hand with the Resolution counter at 4K and at the native resolution; look at the picture; record what the snapshot scale site needs. Risk: delivery (item 5: changes what is translated, so every player retranslates once). S1 observed 2026-12-20: with render_resolution = 4K the counter shows 3840x2160; log "done at 17 sites", "VideoOut source 3840x2160". Picture looks like 1080p to the user (2D art; snapshot scale not applied, S5). S3 observed: with native the counter shows 1920x1080, no hooks installed, no retranslation. Note: the dev build reads user/osl.ini of the repo, not HOME.

## Log
- L1 2026-12-20 user: "si, hagamoslo bien" (to: "¿Empezamos viendo el esfuerzo de C en el traductor?"). Earlier, from findings F2: "como resolucion pone 1920x1080 y no se porque no cambia".
- L2 2026-12-20 Finding: option C (parameterised immediates in the translator) is not needed. The existing site hooks with kSiteSkip replace a `mov` entirely, the translator checks the expected bytes, and `set_site_hook(module, offset, fn)` installs the host function. All resolution sites across the five known builds are one of 7 forms of `mov` with one constant. A SiteHook has no user-data argument, so each site needs its own function (template over an index).
- L5 2026-12-20 user: "el contador sale bien, 3840x2160, el juego yo lo veo bastante parecido o igual". Dev build needs libkosmickrisp_icd.json and libvulkan_kosmickrisp.dylib beside the executable (vk_platform.cpp SelectBundledIcd overrides VK_DRIVER_FILES), else Auto falls back to OpenGL, which cannot work on the macOS window. Follow-up agreed: remove OpenGL from the macOS renderer list in its own branch after this feature.
