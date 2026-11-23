# Upstream baseline — saulob/odin-sphere-leifthrasir-pc

Recorded as part of T2 (import + tree map). This file describes the imported upstream
baseline; keep it factual and update it when a newer upstream release is merged (T9).

## Import facts

- **Upstream**: https://github.com/saulob/odin-sphere-leifthrasir-pc (`git remote upstream`)
- **Imported revision**: `dff2abab7de3f9c796405dc9e82daf4c05e67d1c` — `release: finalize v0.3.0`
- **Merge commit**: `6ec253d` (`--allow-unrelated-histories -X ours` — our README/LICENSE/.gitignore
  win on collision; all upstream files otherwise taken as-is)
- **License**: GPL-2.0-or-later (root `LICENSE`), plus vendored components under their own
  licenses (`gpu/shadps4/LICENSE`, `gpu/third_party/` — sirit, SPIRV-Headers, half, DejaVu
  fonts, smaa)
- **Tracked files at baseline**: 1,052 (387 `.h`, 280 `.cpp`, 44 `.c`, 70 `.py`, 21 `.js`,
  19 `.patch`, 13 `.oslv`)

## What the project is (from upstream README, v0.3.0)

HLE-style port: the original PS4 **x86-64 eboot runs natively** on PC with a replacement for
the PS4 system libraries and a **Vulkan renderer derived from shadPS4** (experimental OpenGL
and D3D11 alternatives). Windows native; Linux and Steam Deck experimental. TRG launcher,
local trophies, self-updater, diagnostics. **No game files included.**

Supported dumps: CUSA05083 (USA 1.00 + 1.01), CUSA01290 (JP 1.00 + 1.02), CUSA05262 (EU
1.00 + 1.01), CUSA03873 (HK + Asian 1.00). USA 1.01 and both CUSA03873 builds locate their
eboot sites by scanning `eboot.bin` instead of a fixed table.

## Tree map (by size)

| Path | Files | Role |
| --- | ---: | --- |
| `gpu/` | 596 | shadPS4-derived video core: `gpu/shadps4/` (+ own LICENSE), `gpu/shim/`, `gpu/third_party/` (sirit/SPIRV, half, fonts, smaa), host shaders |
| `launcher/` | 135 | TRG launcher (Windows-focused UI) |
| `src/` | 75 | Core loader + HLE runtime (see below) |
| `scripts/` | 56 | build/release automation (PowerShell-heavy) |
| `tests/` | 49 | test suite |
| `localization/` | 35 | PT-BR/EN localization |
| `server/` | 26 | lobby server |
| `tools/` | 19 | dev tools (`worker.ps1`, `test*.ps1`, `test-appdir-check.sh`) |
| `packaging/` | 16 | installer/release packaging |
| `assets/` | 15 | launcher artwork |
| `docs/` | 9 | upstream docs |
| `.github/` | 7 | CI workflows |
| `third_party/`, `patches/`, `cmake/` | 8 | support |

### `src/` — loader + runtime

- `loader.c` — PS4 eboot loader (maps the original x86-64 executable)
- `runtime.c` + `runtime_*.c` — PS4 system-library HLE shims: `kernel`, `file`, `memory`,
  `thread`, `mutex`, `rwlock`, `sema`, `eventflag`, `fiber`, `time`, `rtc`, `savedata`,
  `pad`, `audio`, `font`, `services`, `platform`, `log(_posix)`, `redzone`, `cheats`
- Platform/Windows-specific: `compat_win.*`, `*.rc`, `*.manifest`, `isa_emulate.*`,
  `lzcnt_compat.*` — **these are the first macOS porting targets for T3/T5**
- `trophies/` — trophy system

## Build system & notable files

- Root `CMakeLists.txt` (+ `gpu/CMakeLists.txt`, `cmake/`) — CMake is the build system; T3
  ports it to AppleClang (x86_64 Mach-O under Rosetta 2 first, per D5)
- `.recomp.json` — recomp.fyi schema v1 metadata: game "Odin Sphere Leifthrasir", system PS4,
  type `recomp`, original revision 01.00 / serial CUSA05083, targets Windows/Linux/Steam
  Deck — relevant to T10 (native arm64 recompilation path)
- `.recomp.json` + `patches/` + 19 `.patch` files indicate patch/recomp tooling in the
  upstream workflow

## macOS porting watchlist (initial)

1. Windows-only code: `compat_win.*`, `.rc`/`.manifest`, PowerShell scripts/tools
2. Renderer backend: shadPS4 Vulkan → MoltenVK vs Metal decision (T4 ADR)
3. Launcher: Windows-focused UI → needs macOS build path (T3) and bundle (T8)
4. `gpu/shim/` and `gpu/deps.txt` — dependency expectations to be pinned in T3
