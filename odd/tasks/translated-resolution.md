# Render resolution in the translated game (macOS)
Objective: the render resolution chosen in the launcher takes effect in the translated game. Branch: feat/translated-resolution. Delivery: ask-on-risk, one PR per slice. Runner: `osl-tests` and `osl-update-tests` from `tools/build-macos.sh --game-dylib`, plus the translator tests in `recomp/tests`.

## Specs
- S1 "como resolucion pone 1920x1080 y no se porque no cambia": with `render_resolution = 4K` in osl.ini, the Resolution counter shows 3840x2160 (today it shows 1920x1080 while the log says `render target 3840x2160`).
- S2 One translated library serves every resolution: no retranslation when the player changes the setting. Assumption: the first Play after the app update translates once more (the old library has no hook slots).
- S3 Behaviour with the native 1080p resolution does not change, and a game build the translator was not told about keeps working as before.
- S4 How: the translator already supports `site <offset> <expected bytes> skip` hooks and `set_site_hook`; no translator change. The launcher writes the site list for the build's resolution sites and passes `--patches`; the loader sets one hook per site that puts the chosen value in the destination register or memory.
- S5 Out of scope for this feature: the snapshot scale site (`osl_apply_snapshot_scale`, rewritten code, not a constant), cheats, skip intro, bookshelf unlock, title menu exit.

## Tasks
- T1 S4: site list text for a build's resolution sites (pure function with tests; the 7 instruction forms: mov ecx/edx/esi/r8d imm32, movabs rax/rcx imm64, mov dword [rsp+0xf8] imm32). Inline. pending
- T2 S2 S3: `--patches` passed to the translator for the eboot, and the site list in the library cache key. Inline. pending
- T3 S4: the value a site takes for a resolution, and the hook that applies it to the guest registers or memory (shared with osl_apply_resolution, tested on a fake register file). Inline. pending
- T4 S1 S3: loader installs the hooks after the eboot module is registered. Inline. pending
- T5 S1: check by hand with the Resolution counter at 4K and at the native resolution; look at the picture; record what the snapshot scale site needs. Risk: delivery (item 5: changes what is translated, so every player retranslates once). pending

## Log
- L1 2026-12-20 user: "si, hagamoslo bien" (to: "¿Empezamos viendo el esfuerzo de C en el traductor?"). Earlier, from findings F2: "como resolucion pone 1920x1080 y no se porque no cambia".
- L2 2026-12-20 Finding: option C (parameterised immediates in the translator) is not needed. The existing site hooks with kSiteSkip replace a `mov` entirely, the translator checks the expected bytes, and `set_site_hook(module, offset, fn)` installs the host function. All resolution sites across the five known builds are one of 7 forms of `mov` with one constant. A SiteHook has no user-data argument, so each site needs its own function (template over an index).
