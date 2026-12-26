# Validation record

These are historical results from one Intel HD Graphics 4000 (Ivy Bridge GT2, `8086:0166`) system. Publication preparation verified the source series and the accepted binary checksum without rebuilding or rerunning a probe. The evidence below distinguishes stock HASVK, intermediate experimental builds and the final accepted Patch 005. The later 2026-12-18 candidate validation was an unpublished development run and is separate from the accepted-series record.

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

The 004b.4 replay used the 004b.3 driver, official x86-64 DXVK 2.6.2 and `hasvk_report_vk_1_3_version=true`. The D3D11 cube and tessellation processes both exited 0 at feature level 11_0. Captures verified scene labels and overlays; they did not verify all geometry or pixels. The project maintainer separately reported a third-party D3D11 demo running at a 30 FPS cap. The archived manual run logs corroborate DXVK startup, but the visual gameplay assessment is the maintainer's observation.

These runs were historical controls on earlier driver builds. No full Patch 005 DXVK gameplay regression or DXVK 2.7 run is recorded here. See [Limitations](LIMITATIONS.md) for what the version override does and which hard requirements are still missing.

## Unpublished candidate work (2026-12-14)

These results are from an unpublished development tree, not the accepted eight-patch series, and are not part of the source verification above. Both candidates are unaccepted and are not distributed in this repository.

| Candidate | Scope | Recorded result |
| --- | --- | --- |
| VS signed-swizzle | Corrects Ivy Bridge vec4 vertex `MOV_INDIRECT` address encoding for dynamic 32-bit push reads; modifies shared ELK `elk_vec4_generator.cpp`. | 640/640 dynamic 32-bit words matched with the older vertex workaround disabled; stock and accepted Patch 005 scored 0/640. Compiler and older push/Int64 regressions passed, except the 64-bit dynamic path recorded at that stage. The shared-ELK edit is not part of the accepted series. |
| VS-wide | Lowers dynamic 64-bit vertex push reads to 32-bit uniform loads; modifies HASVK `anv_nir_compute_push_layout.c`. | 1,152/1,152 expected 64-bit results matched with the older workaround disabled; 32-bit reads, push ranges, Int64 controls and pipeline forms passed. A synthetic 64-bit draw used 19.17% less GPU time than with the workaround, not a game FPS result. |
| VS-wide, Godot Platformer 3D | Candidate binary, older workaround off, Vulkan 1.2.363, Forward Mobile, X11/XWayland. | Maintainer-observed 90-second playable session with correct rendering and responsive movement; 23.73 FPS over 1,929 intervals under a 24 FPS cap; process exited 0 with no recorded hang or device loss. Compatibility evidence, not a performance comparison. |
| VS-wide, D3D11 application | Candidate binary with `INT_BORDER`, `INT64` and `PUSH256`; DXVK 2.6.2 through Wine. | Failed during startup. DXVK reported `VK_ERROR_DEVICE_LOST` three times; i915 recorded a context reset. Follow-up synthetic compute and barrier probes passed on stock, Patch 005 and VS-wide, but the application hang is unresolved. |

The candidates change shader compilation, are not controlled by an `IVYVK_EXPERIMENTAL_*` switch, and require separate shader caches. A plain rebuild of the development tree produces candidate output, not the accepted Patch 005 binary. These narrow results do not establish conformance, general compatibility or a performance gain.

### Candidate review disposition (2026-12-16)

An independent technical review examined the candidate source and recorded evidence without building Mesa, running a GPU workload or modifying the development source. It qualified both increments for narrowly scoped controlled validation only; neither is accepted into the eight-patch series, and Patch 005 remains the accepted baseline. The review reconciled the 1,152 VS-wide comparisons against saved data and corrected an offline test oracle for 14 values in the eight-shape batch: the expected score changed from 1,010/1,024 to 1,024/1,024 without altering the GPU readbacks. It also recorded that wide depends on signed-swizzle for correctness and that 003a is retained only as an optional control. No new build or GPU run resulted from the review, and its conclusions are limited to the reviewed inputs; the shared-ELK change remains outside the accepted series.

### Controlled four-role validation (2026-12-18)

A controlled validation on the reference GPU compared four explicitly selected drivers without rebuilding Mesa, editing source, changing the system or adopting either candidate:

| Role | Driver configuration | Shared-library SHA-256 |
| --- | --- | --- |
| `S` | Stock Mesa 26.3.2 (`mesa` and `vulkan-intel` `1:26.3.2-1`, driver `26.3.2-arch1.1`) | `0013465ff3db5184b2a2403d98238b3d22c9c928b8599f6afb654a4b04a4019d` |
| `P` | Preserved Patch 005 snapshot, Mesa 26.3.1 at `fec8830e9c` | `0aeded21b118d88b7de14f8e6eb037c196b83027a04449516b6eb50166423c0a` |
| `N` | VS signed-swizzle candidate, Mesa 26.3.1 | `43a2085282d26b46ec73c59b5ff482112f2ae965db802dde31baea11f070ebd7` |
| `W` | VS-wide candidate (signed-swizzle plus wide), Mesa 26.3.1 | `c70b97e12a943c3d74b33b56a021e48952474a4a10c36d51f413d5d74231057a` |

The four roles resolved to distinct libraries, inodes, SHA-256 digests and pipeline-cache UUIDs, and the loaded driver path was verified for each role. Runs used explicit ICD manifests, `hasvk_report_vk_1_3_version=false`, `MESA_SHADER_CACHE_DISABLE=true`, private caches and 20-second process bounds; the six `IVYVK_EXPERIMENTAL_*` flags were `0` unless a case required one. The focused matrix recorded 191 processes (peak CPU package temperature 81.0 °C), and follow-up checks recorded 24 runs (peak 76.0 °C). No hangs, timeouts, resets or `VK_ERROR_DEVICE_LOST` occurred, and post-run binary hashes matched the pre-run hashes.

#### Focused four-role matrix

| Scope | `S` | `P` | `N` | `W` |
| --- | --- | --- | --- | --- |
| Feature enumeration, 203 fields, switches off | Identical across roles | Identical | Identical | Identical |
| Static 32-bit push reads | 512/512 | 512/512 | 512/512 | 512/512 |
| Dynamic 32-bit push reads, 003a off | 0/640 | 0/640 | 640/640 | 640/640 |
| Dynamic 32-bit push reads with 003a fallback | n/a | 1,024/1,024 | 1,024/1,024 | 1,024/1,024 |
| Int64 capability check, switch off | Skip (`rc=77`) | Skip (`rc=77`) | Skip (`rc=77`) | Skip (`rc=77`) |
| Original 128-byte 64-bit `push_dynamic` (Int64) | n/a | 0/128 | 8/128 | 128/128 |
| Original 128-byte 64-bit `push_dynamic` (Int64 + 003a) | n/a | 128/128 | 128/128 | 128/128 |
| Eight 64-bit shapes with 4-byte tail update | n/a | 0/128 on two shapes | 0/128 on two shapes | 1,024/1,024 across all eight |
| Push ranges (low128, high128, full256) | low128 static passes; dynamic fails 16/32×2 | same; 003a fallback passes | all tested cases pass | all tested cases pass |
| Static qword and shift controls | n/a | n/a | 896/896 | 896/896, byte-identical to `N` |
| Pipeline-library controls | n/a | 960/960 words | 960/960 words | 960/960 words |

`N` and `W` produced matching BLAKE3 hashes for Row 2; `P` and `N` produced the same broken DF-indirect shader hash in Row 5. Row 9's pipeline-library results matched across `P`, `N` and `W`.

#### Discriminators and containment

- Control-flow, swizzle and alignment discriminators (`per_vertex_alt`, `branch_halves`, `reg_pressure`, `swz_xxxx`, `swz_yyxx`, `swz_wzyx`, `swz_zwxy`, `dword_off_4/12/16/28`) each scored 256/256 on both `N` and `W`, while `S` and `P` scored between 0/256 and 128/256. `swz_wzyx` used `0x8c048c04V` on `N` and `W` versus `0x048c048cUV` on `S` and `P`; `swz_zwxy` used `0xc840c840V` versus `0x40c840c8UV`.
- `qword_off8_tail128` (4-byte update at byte 124) scored 64/128 on `P` and `N` (DF-indirect difference 8) and 128/128 on `W`; `qword_off8_tail256`, `u64vec3_stride_tail128` and `qword_late_folded` scored 128/128 on `W`.
- Compute dynamic low128, high128 and full256 containment passed on all tested roles. Isolated fragment dynamic reads with a static vertex shader passed 256/256 on all four roles. Combined vertex and fragment dynamic low128 failed `S` and `P` as expected (16/32×2, `rc=1`) and passed `N` and `W` (32/32×2, `rc=0`).

#### Follow-up containment and reachability (2026-12-18)

- **GS and TES containment:** `P`, `N` and `W` produced byte-identical native shader hashes in each stage (`238193b1138400f7` for GS and `bcc7da8eafbeb11d` for TES), confirming the vertex-stage guard leaves geometry and tessellation stages unchanged. Score distributions were GS `S` 0/256, `P` 8/256, `N` 8/256, `W` 0/256; TES `S` 8/256, `P` 0/256, `N` 8/256, `W` 0/256. Pixels were rendered, not clear color, with all four components identical per pixel, showing both stages still exhibit the pre-existing `0xc840c840UV` dynamic push-constant failure seen in vertex; extending the fix to GS or TES would be a separate change.
- **Reachability probes:** `half_reg_base`, `ind_subnr_zw`, `xxxx_scalar_arr` and `xxxx_vec4_x_only` all scored 256/256 on `N` and `W` (and 0/256–200/256 on `S` and `P`). In each case the generated code kept `reg.subnr=0`, `indirect.subnr=0` (`<8,4,0>UW`) and `ELK_SWIZZLE_XYZW` (`0x40c840c8V`): NIR folded the `half_reg_base` offset into the dynamic source, and ELK moved `.z` and `.w` indices into `.x`. Nonzero subregister indices and the `ELK_SWIZZLE_XXXX` bypass were not reached through these legal GLSL client shaders.
- **Not tested or unresolved:** nonzero physical `reg.subnr` or `indirect.subnr`, the `ELK_SWIZZLE_XXXX` bypass and scalar-layout cross-vec4 16-byte loads remain unexercised; testing the first two directly would require an isolated compiler unit test. The reported D3D11 application hang remains unresolved, and these results are not Vulkan CTS conformance or acceptance into the series.

### Stock-control drift (2026-12-15)

The recorded earlier validation runs used Mesa 26.3.1 builds and the stock package available at that time. On 2026-12-15 the system Mesa and vulkan-intel packages moved to `1:26.3.2-1` (Mesa 26.3.2), which includes upstream HASVK event-wait (`62deb4d`) and WSI swapchain image-type (`ab1c09b`) fixes absent from the pinned 26.3.1 baseline. The 2026-12-18 candidate validation exercised the 26.3.2 stock package separately as role `S`; it still exhibited the dynamic vertex push-read failure (0/640) and reported the same 203 feature fields. The accepted Patch 005 build was neither rebuilt nor repointed. Historical 26.3.1 validation records remain separate from these new stock-package comparisons, which do not establish the effects of the 26.3.2-only fixes.

## Mesa 26.3.3 rebase verification (2026-12-26)

This is a new verification run, separate from the historical 26.3.1, stock 26.3.2 and unpublished candidate records above. It does not rerun the historical feature-enumeration, pipeline-library or DXVK checks.

- The accepted nine-patch series was rebased onto `mesa-26.3.3` (`fdf425f62482414d8de33b623f2519819b5cb6a0`, system packages `mesa` and `vulkan-intel` `1:26.3.3-1`). All nine patches applied cleanly with no patch-file changes, and `git diff --check` passed. This base includes the upstream Mesa 26.3.2 `vkCmdWaitEvents2` handling (`62deb4d`) and WSI swapchain image-type (`ab1c09b`) fixes.
- ELK unit tests (`cmod_propagation_vec4_test.*:dead_code_eliminate_vec4_test.*`): **44/44 passed** (29 cmod + 15 DCE).
- Isolated release HASVK built with the documented `docs/BUILD.md` flags and `ninja -j1`: `libvulkan_intel_hasvk.so` SHA-256 `71123c469f73d27d2e23dfc7af87b9c8620c102af49c56f850db9b0105dd5a17`; generated development manifest `api_version` `1.3.363`.
- All five test fixtures compiled with zero warnings and passed `spirv-val --target-env vulkan1.2`.
- Bounded GPU probes (**10/10 passed**) with the development manifest, `hasvk_report_vk_1_3_version=false`, `MESA_SHADER_CACHE_DISABLE=true` and 20-second process bounds:
  - `border-matrix`: float, uint (`INT_BORDER=1`) and sint (`INT_BORDER=1`) standard cases each reported PASS (32/32 components each).
  - `push256-probe`: low 128 (default off), full 256 and high 128 (`PUSH256=1`) each reported PASS on full upload and partial tail update.
  - `push256-graphics`: `vs 0 256` and `fs 0 256` (`PUSH256=1`) each reported 64/64 per draw on full and partial uploads.
  - `push256-dynamic`: `compute 0 256` (`PUSH256=1`) reported 512/512 per dispatch; `graphics vs 0 256` (`PUSH256=1`, `VS_PUSH_INDIRECT=1`) reported 64/64 per draw.
- `vulkaninfo --summary` on both the build manifest and the installed side-by-side manifest reported physical-device `apiVersion` 1.2.363, driver version 26.3.3, and `driverInfo` `Mesa 26.3.3 (git-fdf425f624)` on Intel HD Graphics 4000 (`8086:0166`). The installed manifest at `~/.local/share/ivy-vk/current/ivyvk_icd.x86_64.json` uses the generated manifest's `api_version` `1.3.363`; no hangs, timeouts or device losses occurred.
