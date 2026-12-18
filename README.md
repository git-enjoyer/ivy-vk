# IvyVK

Experimental Vulkan compatibility work for Intel Ivy Bridge integrated graphics, based on Mesa's HASVK driver.

**Development is active. The accepted experimental baseline is Patch 005.**

IvyVK is an independent, AI-assisted research project. It is not an official Mesa or Intel product, and the changes have not been accepted upstream. The project investigates specific rendering and compatibility problems, reuses Mesa infrastructure, and compares GPU readbacks with reference results and stock controls.

The reference hardware is a Lenovo G580 with an Intel Core i5-3210M, Intel HD Graphics 4000 (Ivy Bridge GT2, PCI `8086:0166`) and 12 GB RAM, running Arch Linux, Wayland and the i915 kernel driver. The tested physical-device API is Vulkan **1.2.363** with the version-reporting override off. The historical D3D translation baseline is official 64-bit DXVK 2.6.2 through Wine.

## Mesa components

The series changes seven files in Intel's HASVK Vulkan driver (`src/intel/vulkan_hasvk/`) and four in the shared Intel ELK compiler (`src/intel/compiler/elk/`): two vec4 optimization passes and their regression tests. Mesa's common NIR and Vulkan runtime code, Intel Crocus OpenGL and modern ANV Vulkan, Nouveau OpenGL and NVK Vulkan are unchanged. The series also leaves the Linux kernel drivers, including i915 and Nouveau, unchanged.

DXVK and Wine were used for application compatibility testing but were not modified. The two unpublished candidates described below add one HASVK file and one shared ELK file; they are not part of this accepted series.

## Accepted baseline

- Mesa tag: `mesa-26.3.1`
- Mesa commit: `fec8830e9c94b1d67f3d8469467d5529fb2978cd`
- SHA-256 of the historical accepted Patch 005 shared library: `0aeded21b118d88b7de14f8e6eb037c196b83027a04449516b6eb50166423c0a`

The library hash identifies the specific binary used for the recorded validation. This repository distributes source diffs; a local build may produce a different hash. All eight patches were applied in a temporary Git index at the pinned revision and the 11 resulting source files matched the accepted development files byte for byte. The clean build recipe and packaged test instructions have not been executed as part of this source verification. For a copy-paste build and smoke check, see the [quick start](docs/BUILD.md#quick-start).

## Development status and unpublished candidates

Development continues outside this repository. The eight-patch series below is the accepted Patch 005 baseline and the only scope reviewed for this publication. Two later unpublished candidates are **not** part of it, are not distributed here, and have not been accepted into the series:

- **VS signed-swizzle** corrects Ivy Bridge vec4 vertex `MOV_INDIRECT` address encoding for dynamic 32-bit push reads and modifies shared ELK `elk_vec4_generator.cpp`. The recorded probe matched 640/640 dynamic words with the older vertex workaround disabled; stock and accepted Patch 005 scored 0/640. The shared-ELK change is not part of the accepted series or this publication.
- **VS-wide** lowers dynamic 64-bit vertex push reads to 32-bit uniform loads and modifies HASVK `anv_nir_compute_push_layout.c`. The recorded probe matched 1,152/1,152 expected 64-bit results with the older workaround disabled. A 90-second Godot Platformer 3D session was playable with correct rendering and no recorded device loss. A later D3D11 application test through Wine/DXVK failed with repeated `VK_ERROR_DEVICE_LOST` and an i915 context reset; the hang is unresolved. Wide depends on signed-swizzle for correctness and is not a standalone repair; 003a remains an optional control.

An independent technical review dated 2026-12-16 examined the candidate source and recorded evidence. It qualified both increments for narrowly scoped controlled validation only, not for adoption into the patch series. Patch 005 remains the accepted baseline. No new build or GPU run was part of that review, and its scope is limited to the reviewed inputs; it does not cover nonzero physical subregister bases, other ELK consumers or conformance.

On 2026-12-18 a controlled four-role validation compared stock Mesa 26.3.2 (`S`), the preserved Patch 005 snapshot (`P`) and the two local candidate binaries (`N` signed-swizzle; `W` signed-swizzle plus VS-wide) using explicit ICD manifests, disabled shader disk caches and bounded runs. All four reported identical 203 feature fields, with no hangs, timeouts or device losses. With the older vertex workaround off, `N` and `W` matched 640/640 dynamic 32-bit words while `S` and `P` scored 0/640. With Int64 enabled and the older workaround off, `W` matched 128/128 original 128-byte dynamic 64-bit words while `P` and `N` failed (0/128 and 8/128); with the workaround enabled all three matched 128/128. Across the eight shape cases, `W` matched 1,024/1,024 while `P` and `N` scored 0/128 on the two tested failing shapes, confirming that signed-swizzle alone does not fix those 64-bit reads. Follow-up GS/TES containment checks confirmed both stages remain unchanged across Patch 005 and the candidates, and still exhibit the same pre-existing `0xc840c840UV` dynamic push-read failure seen in vertex. Reachability probes passed on `N` and `W` without reaching nonzero physical register or indirect subregisters, the `ELK_SWIZZLE_XXXX` bypass or scalar-layout cross-vec4 loads. See [the validation record](docs/VALIDATION.md#controlled-four-role-validation-2026-12-18) for the matrix and limitations.

Both candidates change shader compilation, are not controlled by an `IVYVK_EXPERIMENTAL_*` switch, and require separate shader caches. A plain rebuild of the unpublished development tree produces candidate output, not the accepted Patch 005 binary. These results are narrow compatibility evidence, not conformance or performance claims, and they are not part of the accepted Patch 005 validation record. No driver rebuild, source edit, system change or candidate adoption was performed by the 2026-12-18 validation.

## Stock-control drift

On 2026-12-15 the system Mesa and vulkan-intel packages were updated from `1:26.3.1-3` to `1:26.3.2-1`. The accepted Patch 005 build and its validation record remain pinned to Mesa 26.3.1; a separate preserved copy of the accepted binary was kept, the live manifest was not repointed, and no post-upgrade rebuild of Patch 005 is recorded. The preserved binary was exercised alongside the 26.3.2 stock package in the 2026-12-18 candidate validation.

Mesa 26.3.2 includes two upstream fixes absent from the 26.3.1 baseline: `62deb4d` (`hasvk: Fix vkCmdWaitEvents2 handling`) and `ab1c09b` (`vulkan/wsi: Preserve the swapchain image type`). Only a clean-application check was performed for those fixes; they were not applied, built or tested in the pinned tree. Current stock HASVK therefore differs from both the historical stock controls and the pinned patched build. Treat it as a separate control and record its package version. The 2026-12-18 candidate validation used stock 26.3.2 as its own control (`S`) and still observed the dynamic vertex push-read failure (0/640); those comparisons do not establish the effects of the 26.3.2-only fixes.

## Vulkan capabilities and fixes

| Patch | Purpose |
| --- | --- |
| [001](patches/ivyvk-001-experimental-border-color.patch) | Experimentally advertise `VK_EXT_custom_border_color`; validated for a narrow format-specified floating-point case |
| [002](patches/ivyvk-002-immutable-int-border-probe.patch) | Explicit lowering for standard opaque-white borders on eligible immutable 2D integer samplers in compute |
| [003](patches/ivyvk-003-experimental-push256.patch) | Experimentally raise the advertised push-constant limit from 128 to 256 bytes |
| [003a](patches/ivyvk-003a-vs-push-indirect.patch) | Work around incorrect dynamic vertex push-constant reads |
| [004](patches/ivyvk-004-experimental-shader-int64.patch) | Expose existing software `shaderInt64` lowering |
| [004b.2](patches/ivyvk-004b2-vec4-cmod.patch) | Correct ELK vec4 conditional-modifier propagation across different writemasks |
| [004b.3](patches/ivyvk-004b3-vec4-dce.patch) | Correct ELK vec4 predicate liveness and null-destination writemasks |
| [005](patches/ivyvk-005-pipeline-library.patch) | Opt-in registration of standalone `VK_KHR_pipeline_library` revision 1, without graphics pipeline library creation or linking |

All six HASVK experiment switches default off. Patch 003 still changes internal push-constant handling, and both ELK corrections apply regardless of the switches. Buffer device address and descriptor indexing remain unavailable. See [runtime options and limitations](docs/LIMITATIONS.md) for the tested scope of each switch.

Use [the patch order](patches/series) and [SHA-256 checksums](patches/SHA256SUMS) with the [isolated build instructions](docs/BUILD.md). Validation-only milestones and deferred feasibility assessments do not add patches.

## Applications and games tested

| Workload | Driver configuration | Recorded result |
| --- | --- | --- |
| `vulkaninfo` and `vkmark` | Separate unmodified Mesa HASVK build, selected through its own ICD | `vulkaninfo` enumerated Intel HD Graphics 4000 at native device API 1.2.363; `vkmark` completed a graphics smoke run. |
| Native Vulkan graphics and compute probes | Stock HASVK, Patch 004b.3 and Patch 005, selected separately; native API with the version override off. Tested Patch 005 with `IVYVK_EXPERIMENTAL_PIPELINE_LIBRARY` off and at `1`, including a device that requested the extension. | All 21 complete-pipeline cases passed across these configurations, including the empty library-list case (3,776 exact readback comparisons in total). |
| AIO Graphics Test: D3D11 cube and tessellation | Patch 004b.3, official x86-64 DXVK 2.6.2 through Wine, with the combined settings below | Both automated runs exited 0 at D3D feature level 11_0. Captures verified scene labels and overlays; they did not verify scene geometry or full pixel correctness. |
| Crystal Project Demo | Later manual Patch 004b.3 run with DXVK 2.6.2 through Wine, using the same combined settings and `DXVK_FRAME_RATE=30` | Logs corroborate launch; the project maintainer reported gameplay at the 30 FPS cap. |

The historical 004b.3 DXVK configuration used `VK_DRIVER_FILES`, `hasvk_report_vk_1_3_version=true` (reported device API 1.3.363), and `MESA_SHADER_CACHE_DISABLE=true`. Under the `IVYVK_EXPERIMENTAL_` prefix, it set `INT_BORDER=1`, `PUSH256=1`, `VS_PUSH_INDIRECT=1`, `INT64=1` and `BORDER_COLOR=0`. The version override changes reporting only. Patch 005 gameplay and native Vulkan game compatibility are unverified; unmodified DXVK 2.7 remains unsupported. Full Vulkan conformance testing has not been run, and the smoke tests and capped gameplay establish no performance gain.

The VS-wide candidate application results and the 2026-12-18 candidate validation described under [Development status and unpublished candidates](#development-status-and-unpublished-candidates) are candidate-only and are not part of this accepted-series table.

See the [validation record](docs/VALIDATION.md) for earlier readbacks and compiler tests and the [test sources](tests/README.md) for selected sampler and push-constant probes.

## Arch Linux package updates

IvyVK is built and used independently of the distribution-provided Mesa installation. Its patched Vulkan library and ICD manifest reside outside system package directories, and applications select the driver explicitly through `VK_DRIVER_FILES`.

With that layout, ordinary Arch Linux package updates do not overwrite IvyVK's source patches, local driver binaries or saved snapshots. The local binary still links against system libraries such as `libdrm`, `libwayland-client` and `libstdc++`. An incompatible dependency update can require a rebuild against the updated libraries. Changes to the Vulkan loader, kernel or display stack can also affect runtime behavior and warrant revalidation. A system update to Mesa/vulkan-intel `1:26.3.2-1` was recorded on 2026-12-15; the accepted Patch 005 binary remains the pinned 26.3.1 build, and no post-upgrade rebuild is recorded. The preserved Patch 005 binary was run separately alongside stock 26.3.2 in the 2026-12-18 candidate validation.

The patch series targets Mesa 26.3.1 at a pinned upstream revision. Applying it to newer Mesa versions may require source adaptation and regression testing.

IvyVK does not require holding back system Mesa packages, performing partial system upgrades, replacing system ICD manifests or modifying package-manager settings.

## Nouveau and other graphics drivers

The isolated build includes HASVK as its only Vulkan driver and no Gallium drivers. It neither requires nor replaces the system's Nvidia drivers or other Mesa driver libraries.

HASVK, Nouveau's Gallium OpenGL driver and NVK share common Mesa infrastructure such as NIR and system facilities such as `libdrm` and Linux DRM. HASVK and NVK also use Mesa's common Vulkan runtime and the system Vulkan loader. Their hardware-specific code is separate: HASVK uses Intel ELK and i915 on Ivy Bridge, while NVK uses Nvidia's NAK backend and the Nouveau kernel driver. Nouveau and NVK do not use Intel ELK.

On a mixed Intel/Nvidia system, selecting only the IvyVK ICD with `VK_DRIVER_FILES` limits that Vulkan process to the selected ICD; it does not change the Nvidia driver configuration. Concurrent operation with modified Nouveau or NVK drivers has not been validated.

## Research and attribution

Research notes cover [standalone pipeline library](docs/research/005-pipeline-library.md), [buffer device address](docs/research/006-buffer-device-address.md), [descriptor indexing](docs/research/007-descriptor-indexing.md) and [IvyDXVK feasibility](docs/research/ivydxvk-001.md).

[Mesa](https://gitlab.freedesktop.org/mesa/mesa) and [DXVK](https://github.com/doitsujin/dxvk) are separate upstream projects.

## Licensing

Original IvyVK contributions, documentation and test material are licensed under the MIT License. Existing upstream material retains its applicable copyright and licensing terms. See [LICENSE](LICENSE) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
