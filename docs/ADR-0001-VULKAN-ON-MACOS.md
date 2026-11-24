# ADR-0001: Vulkan on macOS via pluggable ICD driver (MoltenVK primary, KosmicKrisp switch-ready)

- Status: Accepted
- Date: 2026-11-24 (task T4, spec odd/tasks/odin-sphere-mac.md)
- Deciders: odin-sphere-mac session (el Gentleman) with user "continuemos"
- Context machine: Apple Mac mini M2 Pro, macOS 27.2.1 (arm64)

## Context

The saulob/odin-sphere-leifthrasir-pc renderer is a shadPS4-derived **Vulkan 1.3** renderer:

- Instance target `VK_API_VERSION_1_3` with assert (`gpu/shadps4/video_core/renderer_vulkan/vk_platform.h:21`, `vk_platform.cpp:286-289`).
- Required device extensions: `VK_KHR_swapchain`, `VK_KHR_push_descriptor`,
  `VK_EXT_vertex_attribute_divisor`, `VK_EXT_robustness2` (`vk_instance.cpp:335-343`).
- Feature chain 1.1/1.2/1.3 incl. `timelineSemaphore`, `bufferDeviceAddress`, `drawIndirectCount`,
  `dynamicRendering`, `synchronization2`, `maintenance4`, `subgroupSizeControl`
  (`vk_instance.cpp:288-300`, `:558-581`); dynamic rendering + compute used throughout
  (`vk_scheduler.cpp:165`, `vk_presenter.cpp:507`, `tile_manager.cpp:182`).
- No mesh/task shaders, no ray tracing, no secondary command buffers (searched: not found).
- Renderer size: **63 files, 22,212 lines** (`video_core/renderer_vulkan/`).
- Apple plumbing already present upstream-heritage: `__APPLE__ → VK_USE_PLATFORM_METAL_EXT`
  (`vk_platform.cpp:9-10`), `vkCreateMetalSurfaceEXT` with `CAMetalLayer` (`:109-114`, `:188`),
  and `setenv("VK_DRIVER_FILES", <executable dir>)` (`:263-271`).

Apple has no native Vulkan: a translation layer (Vulkan → Metal) is mandatory either way.

## Options considered

1. **Native Metal backend for gpu/shadps4** — rejected. A rewrite of ~22k lines of renderer,
   immediate divergence from upstream sync (T9), and even shadPS4 (31k stars, multi-year macOS
   support) has never shipped a Metal backend: it runs the same Vulkan renderer through a
   translation driver.
2. **MoltenVK ICD** — chosen as primary. Installed locally: brew `molten-vk 1.4.2`,
   `lib/libMoltenVK.dylib`, ICD `/opt/homebrew/etc/vulkan/icd.d/MoltenVK_icd.json`
   (`api_version 1.4.0`, `is_portability_driver: true`). MoltenVK advertises Vulkan 1.3 since
   1.3.0 (2025-04) and our loader reports instance/device 1.4.357. It is the driver generation
   this vendored shadPS4 code was developed against (shadPS4 ran macOS on MoltenVK until 2026-06).
3. **KosmicKrisp ICD** — chosen as the switch-ready alternate/target. LunarG's Mesa-based
   Vulkan 1.4-conformant driver on Metal 4 (macOS 26+; we are 27.2.1). shadPS4 migrated to it
   upstream in `3590426` "mac: Migrate to KosmicKrisp" (2026-06-13): deployment target 26.0,
   bundles `libvulkan.dylib` + `libvulkan_kosmickrisp.dylib` + `kosmickrisp_mesa_icd.json`,
   drops the MoltenVK submodule. It is **not in Homebrew** today; obtain via LunarG Vulkan SDK
   >= 1.4.363 (matches our brew loader/headers 1.4.363.0) or by building
   `github.com/shadexternals/mesa-kosmickrisp`.

## Decision

**Keep the Vulkan renderer untouched in architecture and run it on a pluggable ICD driver
selected at the existing executable-dir `VK_DRIVER_FILES` seam.**

- **Primary driver now: MoltenVK** (installed, proven, matches vendored code generation).
- **Switch path: KosmicKrisp** — swapping drivers is an ICD json + dylib swap beside the
  executable (T8 packaging), no renderer changes; run a comparison at first boot (T5) and
  adopt KosmicKrisp if MoltenVK gaps bite, mirroring shadPS4's own migration.
- **Rejected: a native Metal backend** (option 1).

## Spike evidence (this machine, 2026-11-24)

Local probes (reproducible):

```
$ vulkaninfo --summary            # default discovery
GPU0: apiVersion = 1.4.357  deviceName = Apple M2 Pro  driverName = MoltenVK
$ VK_DRIVER_FILES=/opt/homebrew/etc/vulkan/icd.d vulkaninfo --summary   # mimics vk_platform.cpp:267 setenv(dir)
GPU0: deviceName = Apple M2 Pro        # loader accepts the directory form too
```

Standalone C spike reproducing the renderer's exact instance creation
(surface + metal_surface, no portability flags):

```
vkCreateInstance(no portability flags)   = -9 VK_ERROR_INCOMPATIBLE_DRIVER   -> FAIL
vkCreateInstance(+ VK_KHR_portability_enumeration
   + VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR) = 0 VK_SUCCESS        -> device: Apple M2 Pro
```

Consequently the companion commit adds the portability opt-in in `vk_platform.cpp`
(`GetInstanceExtensions` + `InstanceCreateInfo.flags`), gated on `__APPLE__` so Linux/Windows
code paths stay byte-identical; `oslgpu` rebuild exit 0.

Required-device-extension matrix on MoltenVK (spike output):

| Requirement | Result |
|---|---|
| VK_KHR_swapchain | OK |
| VK_KHR_push_descriptor | OK |
| VK_EXT_vertex_attribute_divisor | OK |
| VK_EXT_robustness2 | OK (also VK_KHR_robustness2 present) |
| VK_KHR_maintenance5 / VK_EXT_extended_dynamic_state3 / VK_EXT_calibrated_timestamps | OK (optional) |
| timelineSemaphore / bufferDeviceAddress / dynamicRendering / synchronization2 / maintenance4 / subgroupSizeControl | OK |
| **drawIndirectCount (1.2 core)** | **MISSING — MoltenVK/Metal gap** |

## Consequences

- (+) Zero renderer rewrite; keeps T9 upstream sync viable; both drivers swappable at one seam.
- (+) Deployment target unchanged while on MoltenVK; KosmicKrisp would only pin macOS 26+
  (already satisfied on this machine) if adopted.
- (+) The portability patch is required by *any* portability ICD, so it survives the KK switch.
- (-) `drawIndirectCount` is unsupported by MoltenVK: **T5 first-boot verification item** —
  confirm the renderer gates on the unsupported feature (shadPS4 historically ran MoltenVK,
  but our vendored generation must be watched); add fallback if it asserts.
- (-) MoltenVK-vs-game quirks remain a risk class (upstream comments, e.g. 8-bit unorm on Metal
  at `shader_recompiler/.../export.cpp:96`; 2024-era "MoltenVK doesn't exactly comply with
  Vulkan 1.3", shadPS4 issue #578) — tracked per first boot, not blockers for T4.
- (-) Packaging (T8) must bundle the ICD json + driver dylib next to the executable, mirroring
  shadPS4's `AddCopyKosmicKrisp` / former `CopyMoltenVK` CMake targets.

## References

- shadPS4 PR/commit: "mac: Migrate to KosmicKrisp" 3590426 (2026-06-13, PR #4566)
- MoltenVK v1.3.0 release (Vulkan 1.3 support) and KhronosGroup/MoltenVK#1930 (1.3 checklist)
- Mesa docs: KosmicKrisp driver page; LunarG "The State of Vulkan on Apple" (2026-10-15)
- Local: /opt/homebrew/etc/vulkan/icd.d/MoltenVK_icd.json, molten-vk 1.4.2, vulkan-loader 1.4.363.0
- Spec: odd/tasks/odin-sphere-mac.md (T4, L11)

## Amendment (2026-11-24, T5 first boot): MoltenVK is insufficient; use KosmicKrisp

The T4 spike checked extensions, not features. `vulkaninfo` with MoltenVK 1.4.2 on an M2 Pro reports
`robustBufferAccess2 = false` and `nullDescriptor = false`; this renderer requires both (`IsDeviceUsable`,
`vk_instance.cpp` asserts) and also needs `drawIndirectCount`. KosmicKrisp (Mesa on Metal 4) reports all three
as true, so it is the **primary** ICD and MoltenVK is not usable as-is. The ICD is selected beside the
executable (`SelectBundledIcd`, shared by the renderer instance and the launcher's device probe).

