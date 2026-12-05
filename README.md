# IvyVK

Experimental Vulkan compatibility work for Intel Ivy Bridge integrated graphics, based on Mesa's HASVK driver.

**Development is active. The accepted experimental baseline is Patch 005.**

IvyVK is an independent, AI-assisted research project. It is not an official Mesa or Intel product, and the changes have not been accepted upstream. The project investigates specific rendering and compatibility problems, reuses Mesa infrastructure, and compares GPU readbacks with reference results and stock controls.

The reference hardware is a Lenovo G580 with an Intel Core i5-3210M, Intel HD Graphics 4000 (Ivy Bridge GT2, PCI `8086:0166`) and 12 GB RAM, running Arch Linux, Wayland and the i915 kernel driver. The tested physical-device API is Vulkan **1.2.363** with the version-reporting override off. The historical D3D translation baseline is official 64-bit DXVK 2.6.2 through Wine.

## Mesa components

The series changes seven files in Intel's HASVK Vulkan driver (`src/intel/vulkan_hasvk/`) and four in the shared Intel ELK compiler (`src/intel/compiler/elk/`): two vec4 optimization passes and their regression tests. Mesa's common NIR and Vulkan runtime code, Intel Crocus OpenGL and modern ANV Vulkan, Nouveau OpenGL and NVK Vulkan are unchanged. The series also leaves the Linux kernel drivers, including i915 and Nouveau, unchanged.

DXVK and Wine were used for application compatibility testing but were not modified.

## Accepted baseline

- Mesa tag: `mesa-26.3.1`
- Mesa commit: `fec8830e9c94b1d67f3d8469467d5529fb2978cd`
- SHA-256 of the historical accepted Patch 005 shared library: `0aeded21b118d88b7de14f8e6eb037c196b83027a04449516b6eb50166423c0a`

The library hash identifies the specific binary used for the recorded validation. This repository distributes source diffs; a local build may produce a different hash. All eight patches were applied in a temporary Git index at the pinned revision and the 11 resulting source files matched the accepted development files byte for byte. The clean build recipe and packaged test instructions have not been executed as part of this source verification.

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
| Crystal Project Demo | Later manual Patch 004b.3 run with DXVK 2.6.2 through Wine, using the same combined settings and `DXVK_FRAME_RATE=30` | Logs corroborate launch; the owner reported gameplay at the 30 FPS cap. |

The historical 004b.3 DXVK configuration used `VK_DRIVER_FILES`, `hasvk_report_vk_1_3_version=true` (reported device API 1.3.363), and `MESA_SHADER_CACHE_DISABLE=true`. Under the `IVYVK_EXPERIMENTAL_` prefix, it set `INT_BORDER=1`, `PUSH256=1`, `VS_PUSH_INDIRECT=1`, `INT64=1` and `BORDER_COLOR=0`. The version override changes reporting only. Patch 005 gameplay and native Vulkan game compatibility are unverified; unmodified DXVK 2.7 remains unsupported. Full Vulkan conformance testing has not been run, and the smoke tests and capped gameplay establish no performance gain.

See the [validation record](docs/VALIDATION.md) for earlier readbacks and compiler tests and the [test sources](tests/README.md) for selected sampler and push-constant probes.

## Arch Linux package updates

IvyVK is built and used independently of the distribution-provided Mesa installation. Its patched Vulkan library and ICD manifest reside outside system package directories, and applications select the driver explicitly through `VK_DRIVER_FILES`.

With that layout, ordinary Arch Linux package updates do not overwrite IvyVK's source patches, local driver binaries or saved snapshots. The local binary still links against system libraries such as `libdrm`, `libwayland-client` and `libstdc++`. An incompatible dependency update can require a rebuild against the updated libraries. Changes to the Vulkan loader, kernel or display stack can also affect runtime behavior and warrant revalidation. This has not been tested across package upgrades.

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
