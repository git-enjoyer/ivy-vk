# Limitations and experimental options

The tested physical device reports **Vulkan 1.2.363** with the version-reporting override off. Tests used one Intel HD Graphics 4000 (Ivy Bridge GT2) system. Other generations, machines and 32-bit workloads have not been comprehensively tested. Full Vulkan CTS conformance has not been run; the Vulkan validation layer was unavailable for the Patch 005 pipeline tests.

## Default-off switches

All six experiments default off. Set only the switches needed for a specific probe.

| Switch | Effect when set to `1` | Tested scope and limitations |
| --- | --- | --- |
| `IVYVK_EXPERIMENTAL_BORDER_COLOR` | Advertise `VK_EXT_custom_border_color` on Ivy Bridge | Narrow format-specified custom floating-point case. Integer custom colors and the extension's full sampling semantics are not established. |
| `IVYVK_EXPERIMENTAL_INT_BORDER` | Enable explicit integer-border lowering | Normalized nearest, immutable 2D integer samplers in compute, explicit LOD 0, standard opaque-white border. General integer samplers and custom integer borders are unverified. |
| `IVYVK_EXPERIMENTAL_PUSH256` | Report a 256-byte push-constant limit (default 128 bytes) | Tested ranges and stages only. Patch 003 also changes internal storage and offsets independently of the reported limit. |
| `IVYVK_EXPERIMENTAL_VS_PUSH_INDIRECT` | Lower dynamic vertex push-constant indexing | Workaround for tested vertex accesses; can increase shader size. |
| `IVYVK_EXPERIMENTAL_INT64` | Advertise `shaderInt64` with existing software lowering | Tested arithmetic and stage coverage is limited. Division was expensive in compiler output. No Int64 atomics or buffer device address follows from `shaderInt64`. |
| `IVYVK_EXPERIMENTAL_PIPELINE_LIBRARY` | Register standalone `VK_KHR_pipeline_library` revision 1 on Ivy Bridge (literal `1` only) | Complete pipelines and an empty library list. No graphics library creation/linking, ray-tracing pipeline or shader enqueue support. |

The two shared ELK corrections apply regardless of the switches. Use an actual stock build for a stock control.

## Application compatibility and performance

- Buffer device address and descriptor indexing remain unavailable; see the [address](research/006-buffer-device-address.md) and [descriptor indexing](research/007-descriptor-indexing.md) assessments.
- Unmodified DXVK 2.7 remains unsupported. Its independent Vulkan and feature requirements are unmet; Patch 005 only addresses the standalone pipeline library name when enabled. No DXVK 2.7 startup attempt was part of Patch 005 validation.
- The tested official DXVK 2.6.2 setup requires Mesa's existing `hasvk_report_vk_1_3_version=true` override. It changes the reported API version without adding Vulkan 1.3 capabilities. Keep it off for native Vulkan correctness testing.
- No general performance gains have been demonstrated. Compiler instruction counts and cycle estimates are not timing measurements. Capped gameplay and application counters do not establish a performance improvement.
- Patch 005 gameplay, broader native Vulkan game coverage and complete standalone replay of the archived validation are outstanding.
