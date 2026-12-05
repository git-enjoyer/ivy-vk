# Validation record

These are historical results from one Intel HD Graphics 4000 (Ivy Bridge GT2, `8086:0166`) system. Publication preparation verified the source series and the accepted binary checksum without rebuilding or rerunning a probe. The evidence below distinguishes stock HASVK, intermediate experimental builds and the final accepted Patch 005.

## Native Vulkan and controls

- The unmodified local HASVK build enumerated the expected GPU through its ICD, and `vkmark` completed a native graphics smoke run. The distribution's stock HASVK also reported physical-device API 1.2.363. Benchmark records do not establish a performance difference.
- Correctness probes selected a single ICD explicitly, left the Vulkan 1.3 reporting override off, disabled Mesa's shader disk cache and compared GPU readback to a CPU reference. The focused Patch 005 cases used five-second fence waits and 20-second process bounds.
- Stock HASVK did not expose `shaderInt64` and reported a 128-byte push-constant limit. It served as a 32-bit and low-range control, not an Int64 test configuration.

## Earlier feature and ELK validation

| Scope | Recorded result and control |
| --- | --- |
| 001 — custom float border | On the accepted 004b.3 regression run, fractional custom colors and the standard float control matched 8/8 components each. Stock standard float matched 8/8; the project default skipped the custom case because the extension was absent. |
| 002 — immutable integer border | On 004b.3, the signed and unsigned opaque-white cases matched 8/8 each. Runtime-coordinate matrices matched 32/32 components each for signed, unsigned and float, covering four in-bounds texels and four border samples. Stock float matched 32/32. The simple unsigned immutable probe with lowering off mismatched all eight components as expected. |
| 003 — static push constants | On 004b.3, full 256-byte reads matched 512/512 per compute dispatch and 64/64 per draw in each graphics stage tested (vertex and fragment). The 128-byte range at byte 128 matched 256/256 per dispatch and 32/32 per draw. Full uploads and partial tail updates passed. Stock and default-off low-128 controls passed; the 256-byte compute case skipped below the advertised limit. |
| 003a — dynamic push indexing | On 004b.3 with the vertex workaround, combined vertex/fragment low-128, full-256 and upper-128 cases matched 32/32, 64/64 and 32/32 per draw. The low-range graphics control with the workaround off produced the expected 16/32 on stock and 004b.3. Dynamic full-range compute matched 512/512 per dispatch and did not need the vertex workaround. |
| 004 / 004a — Int64 compute | The 004b.4 replay on 004b.3 matched 2,688/2,688 basic and 3,072/3,072 extended results, including round trips, arithmetic, shifts, comparisons, conversions, bitwise operations, division/remainder and chained cases. |
| 004b.2 — ELK conditional modifiers | Four new cross-writemask cases failed before the correction; all 36 compiler unit tests passed after. Six vertex shift variants matched 768/768 packed Int64 results and 1,536/1,536 framebuffer components. |
| 004b.3 — ELK dead-code elimination | Seven of 46 compiler tests failed before the correction; all 46 passed after. The vertex Int64 regression again matched all 768 packed results and 1,536 components. A 32-bit control showed the old writemask widening in intermediate code without a readback mismatch for that control. |
| 004b.4 — Int64 graphics replay on 004b.3 | 9,088/9,088 comparisons across 60 expected-passing draws, including vertex and fragment arithmetic, flat interfaces, push cases and 32-bit controls. Three further draws completed with the expected dynamic vertex push mismatches. |
| 004c — broader stage and memory tests on 004b.3 | 22/22 cases passed: 16 Int64 cases and six 32-bit graphics controls. The tests covered geometry and tessellation, signed and unsigned vectors, uniform, storage and shared memory, and four compute workgroup sizes. |

004a, 004b, 004b.1, 004b.4 and 004c were validation or diagnosis milestones. The underlying source changes are listed in [the patch series](../patches/series). The modified ELK regression source is part of 004b.2 and 004b.3. The historical harness linked the relevant test units with the configured compiler archives and GoogleTest, since the historical Mesa build had its full test targets disabled.

## Final accepted Patch 005

With the pipeline-library switch unset, `0`, empty, `true` or `01`, Patch 005 enumerated the same 117 device extensions as the stock and 004b.3 controls. The literal option value `1` added exactly one extension: `VK_KHR_pipeline_library` revision 1. Requesting only that extension, with no optional feature chain, succeeded only when it was advertised. `VK_EXT_graphics_pipeline_library` was unavailable in every configuration.

The test ran ordinary render-pass graphics, dynamic-rendering graphics with maintenance5 `flags2`, ordinary compute and maintenance5 `flags2` compute against stock, 004b.3, Patch 005 disabled, Patch 005 advertised but not requested, and Patch 005 requested. The requested configuration added one complete graphics pipeline with a correctly typed empty library list. **All 21 cases and 3,776 exact comparisons passed**. No actual pipeline libraries were created or linked.

All **203** queried feature fields matched across stock, 004b.3 and isolated Patch 005 default and opt-in configurations. Twenty-four checked address/indexing fields remained false. A focused combined opt-in replay matched the 004b.3 results: 1,152/1,152 Int64 compute comparisons, 32/32 in each integer border matrix, and 64/64 per draw for full upload and partial tail update with dynamic vertex/fragment push constants.

The Patch 005 test configuration used no Vulkan pipeline cache and there were no reported GPU timeouts or device losses. The validation layer was unavailable. The extension toggle did not change the cache UUID within the Patch 005 binary; the preserved 004b.3 library had a different build ID and cache UUID. These checks do not replace conformance testing.

## Historical DXVK 2.6.2 through Wine

The 004b.4 replay used the 004b.3 driver, official x86-64 DXVK 2.6.2 and `hasvk_report_vk_1_3_version=true`. The D3D11 cube and tessellation processes both exited 0 at feature level 11_0. Captures verified scene labels and overlays; they did not verify all geometry or pixels. The project owner separately reported Crystal Project Demo gameplay at a 30 FPS cap. The archived manual run logs corroborate DXVK startup, but the visual gameplay assessment is the owner's observation.

These runs were historical controls on earlier driver builds. No full Patch 005 DXVK gameplay regression or DXVK 2.7 run is recorded here. See [Limitations](LIMITATIONS.md) for what the version override does and which hard requirements are still missing.
