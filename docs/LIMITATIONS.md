# Limitations and experimental options

The tested physical device reports **Vulkan 1.2.363** with the version-reporting override off. Tests used one Intel HD Graphics 4000 (Ivy Bridge GT2) system. Other generations, machines and 32-bit workloads have not been comprehensively tested. Full Vulkan CTS conformance has not been run; the Vulkan validation layer was unavailable for the Patch 005 pipeline tests.

## Default-off switches

All six experiments default off. Set only the switches needed for a specific probe.

| Switch | Effect when set to `1` | Tested scope and limitations |
| --- | --- | --- |
| `IVYVK_EXPERIMENTAL_BORDER_COLOR` | Advertise `VK_EXT_custom_border_color` on Ivy Bridge | Narrow format-specified custom floating-point case. Integer custom colors and the extension's full sampling semantics are not established. |
| `IVYVK_EXPERIMENTAL_INT_BORDER` | Enable integer-border lowering and missing-channel swizzles for integer views on Ivy Bridge (005a) | Normalized nearest, immutable 2D integer samplers in compute, explicit LOD 0, standard opaque-white border. General integer samplers and custom integer borders are unverified. |
| `IVYVK_EXPERIMENTAL_PUSH256` | Report a 256-byte push-constant limit (default 128 bytes) | Tested ranges and stages only. Patch 003 unconditionally expands `anv_push_constants` by 128 bytes (+4 compute CURBE GRFs when offset 0 is pushed) and fixes IVB constant offsets even when disabled. |
| `IVYVK_EXPERIMENTAL_VS_PUSH_INDIRECT` | Lower dynamic vec4 (VS/TCS/TES/GS) push-constant indexing | Workaround for Gen7 vec4 stages; can increase shader size. Historical GPU validation focused on vertex stage. |
| `IVYVK_EXPERIMENTAL_INT64` | Advertise `shaderInt64` with existing software lowering | Tested arithmetic and stage coverage is limited. Division was expensive in compiler output. No Int64 atomics or buffer device address follows from `shaderInt64`. |
| `IVYVK_EXPERIMENTAL_PIPELINE_LIBRARY` | Register standalone `VK_KHR_pipeline_library` revision 1 on Ivy Bridge (literal `1` only) | Complete pipelines and an empty library list. No graphics library creation/linking, ray-tracing pipeline or shader enqueue support. |

The shared ELK corrections (`004b.2`, `004b.3`, `004d`) apply regardless of the switches. Use an actual stock build for a stock control.

## Application compatibility and performance

- Buffer device address and descriptor indexing remain unavailable; see the [address](research/006-buffer-device-address.md) and [descriptor indexing](research/007-descriptor-indexing.md) assessments.
- Unmodified DXVK 2.7 remains unsupported. Its independent Vulkan and feature requirements are unmet; Patch 005 only addresses the standalone pipeline library name when enabled. No DXVK 2.7 startup attempt was part of Patch 005 validation.
- The tested official DXVK 2.6.2 setup requires Mesa's existing `hasvk_report_vk_1_3_version=true` override. It changes the reported API version without adding Vulkan 1.3 capabilities. Keep it off for native Vulkan correctness testing.
- No general performance gains have been demonstrated. Compiler instruction counts and cycle estimates are not timing measurements. Capped gameplay and application counters do not establish a performance improvement.
- Patch 005 gameplay, broader native Vulkan game coverage and complete standalone replay of the archived validation are outstanding.

## Unpublished candidate increments

The unpublished development tree contains two candidate vertex-push increments that are not part of this publication and have not been accepted into the series. An independent technical review dated 2026-12-16 qualified them for narrowly scoped controlled validation only and performed no new build or GPU run. A controlled four-role validation and follow-up checks dated 2026-12-18 then exercised both candidate binaries without rebuilding or adopting them; see [Validation](VALIDATION.md#controlled-four-role-validation-2026-12-18). Patch 005 remains the accepted baseline.

- **VS signed-swizzle** modifies shared ELK `elk_vec4_generator.cpp` to correct Ivy Bridge vec4 vertex `MOV_INDIRECT` address encoding for dynamic 32-bit push reads. The shared-ELK change is not part of the accepted series or this publication.
- **VS-wide** modifies HASVK `anv_nir_compute_push_layout.c` to lower dynamic 64-bit vertex push reads to 32-bit uniform loads. A 90-second Godot Platformer 3D session was playable, but a later D3D11 application test through Wine/DXVK failed with repeated `VK_ERROR_DEVICE_LOST` and an i915 context reset; that hang is unresolved. Wide depends on signed-swizzle for correctness and is not a standalone repair; 003a remains an optional control.

Both candidates are automatic in candidate binaries, are not controlled by an `IVYVK_EXPERIMENTAL_*` switch, and require separate shader caches. Use stock HASVK or a preserved Patch 005 binary for a true control. A plain rebuild of the development tree produces candidate output, not the accepted Patch 005 binary. The candidate evidence is narrow: the review did not establish a candidate-specific blocker for the reviewed inputs, and the 2026-12-18 validation did not reach nonzero physical register or indirect subregister indices, the `ELK_SWIZZLE_XXXX` bypass or scalar-layout cross-vec4 loads. It also confirmed that the pre-existing dynamic push-read failure remains in GS and TES because the guard is vertex-stage only. Do not extrapolate these results to unexercised cases, other ELK consumers, other shader inputs or conformance, and do not treat them as evidence of general compatibility or a performance gain.

## Stock-control drift

On 2026-12-15 the installed Mesa and vulkan-intel packages moved to `1:26.3.2-1` (Mesa 26.3.2), while the accepted Patch 005 build and preserved validation evidence at that time remained pinned to Mesa 26.3.1. Mesa 26.3.2 includes upstream fixes for `vkCmdWaitEvents2` handling (`62deb4d`) and WSI swapchain image type (`ab1c09b`) that were absent from the 26.3.1 baseline. The 2026-12-18 candidate validation used stock 26.3.2 as its own control and still observed the dynamic vertex push-read failure (0/640). Historical 26.3.1 and stock 26.3.2 validation results remain separate from the current base.

The accepted series through 005 is pinned to `mesa-26.3.3` (`fdf425f62482414d8de33b623f2519819b5cb6a0`), which includes the upstream 26.3.2 `vkCmdWaitEvents2` handling and WSI swapchain image-type fixes plus the 26.3.3 changes. Rebase verification on 26.3.3 (44/44 ELK unit tests, release build, 10/10 bounded GPU probes and installed-manifest smoke check) is recorded separately in [Validation](VALIDATION.md). Synchronization and presentation comparisons spanning the 26.3.1 and 26.3.3 bases may reflect this version difference.
