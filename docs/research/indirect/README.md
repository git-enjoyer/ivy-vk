# Ivy Bridge indirect uniform reads: two independent experiments

**Research only, 28 December 2026.** Both patches stay outside [patches/series](../../../patches/series). The CPU test found an address calculation mismatch in pinned Mesa. The geometry and tessellation results on Ivy Bridge are still unknown. No driver from this experiment has been installed.

## What to try first

Run the CPU check below. On hardware, compare Patch 005 against **B alone** using the same geometry (GS) and tessellation evaluation (TES) inputs. Keep the existing indirect workaround off. Start with B because the earlier [hardware record](../../VALIDATION.md) shows failures in these stages with a zero-subregister path that A leaves unchanged. A addresses a second problem best tested with deliberately constructed compiler operands.

A successful B run would justify investigating a common 32-bit solution across vec4 stages. It would establish neither a 64-bit fix nor a remedy for the unresolved Wine/D3D11 reset.

## A. A byte offset is scaled twice

Follow one 32-bit uniform through the pinned sources.

1. [HASVK push layout](https://github.com/chaotic-cx/mesa-mirror/blob/fdf425f62482414d8de33b623f2519819b5cb6a0/src/intel/vulkan_hasvk/anv_nir_compute_push_layout.c#L105-L151) rounds the start down to 32 bytes and rebases uniform loads.
2. [ELK NIR](https://github.com/chaotic-cx/mesa-mirror/blob/fdf425f62482414d8de33b623f2519819b5cb6a0/src/intel/compiler/elk/elk_vec4_nir.cpp#L563-L612) selects a 16-byte uniform slot and emits MOV_INDIRECT for a variable offset. [Hardware register conversion](https://github.com/chaotic-cx/mesa-mirror/blob/fdf425f62482414d8de33b623f2519819b5cb6a0/src/intel/compiler/elk/elk_vec4.cpp#L1711-L1745) passes element 4 for an odd ordinary uniform slot. The [register constructor](https://github.com/chaotic-cx/mesa-mirror/blob/fdf425f62482414d8de33b623f2519819b5cb6a0/src/intel/compiler/elk/elk_reg.h#L413-L431) converts that float element index to byte 16.
3. [generate_mov_indirect](https://github.com/chaotic-cx/mesa-mirror/blob/fdf425f62482414d8de33b623f2519819b5cb6a0/src/intel/compiler/elk/elk_vec4_generator.cpp#L1389-L1447) multiplies the byte offset by 16 again. At GRF 6, byte 16, the intended base is 208. The emitted immediate is 448. The extra 240 bytes span seven and a half GRFs.
4. A separate calculation selects the low unsigned word of a 32-bit index. For a Z selector at byte zero, the current calculation picks byte 4. The low word of Z starts at byte 8. With a starting subregister of 16 the five-bit field also discards high bits. [phys_subnr](https://github.com/chaotic-cx/mesa-mirror/blob/fdf425f62482414d8de33b623f2519819b5cb6a0/src/intel/compiler/elk/elk_reg.h#L204-L251) passes the field through to [Align1 source encoding](https://github.com/chaotic-cx/mesa-mirror/blob/fdf425f62482414d8de33b623f2519819b5cb6a0/src/intel/compiler/elk/elk_eu_emit.c#L198-L209).

[A-byte-units.patch](A-byte-units.patch) uses the base byte offset directly and adds four bytes per index component. The earlier GLSL attempts folded the offset into the dynamic expression and moved the index to X. **No application has been shown to reach these nonzero operands here.** Some synthetic combinations may never be allocated. The immediate-index branch deserves a separate audit and is unchanged.

## B. A distinct encoding with identical nominal byte addresses

The [Ivy Bridge PRM, vol. 4 part 3](https://kiwitree.net/~lina/intel-gfx-docs/prm/ivb/ivb_ihd_os_vol4_part3.pdf) defines GRF SubRegNum in bytes and distinguishes packed unsigned UV (0 through 15) from signed V (−8 through 7). See the data type table and source operand fields. The unsigned sequence is arithmetically valid under that definition. The cause of the earlier hardware divergence remains open.

[B-signed-lanes.patch](B-signed-lanes.patch) independently reconstructs the recorded signed encoding from its lane patterns. It adds 8 to the scalar base and toggles bit 3 of each nibble with XOR 0x88888888. Thus the offsets 0, 4, 8, 12 become −8, −4, 0, 4. Their sums with the adjusted base are unchanged. XXXX omits the second ADD and must omit the bias too.

| Swizzle | Baseline UV | Candidate V |
|---|---|---|
| XYZW | 0xc840c840 | 0x40c840c8 |
| WZYX | 0x048c048c | 0x8c048c04 |
| ZWXY | 0x40c840c8 | 0xc840c840 |

These words agree with the historical disassembly signatures. B is a new implementation. The unpublished VS-only source was unavailable. Both A and B affect the shared IVB vec4 dynamic path for four-byte source types, potentially including TCS and other ELK consumers. Neither is scoped to Vulkan alone. Use isolated builds only.

## Reproduce the CPU experiment

From the IvyVK repository root with Python 3, Git, g++ and UBSan installed, point the script at the pinned Mesa checkout. It verifies the generator digest, works in a temporary directory, and leaves the supplied checkout unchanged.

```sh
python3 docs/research/indirect/check.py ../mesa-ivyvk-build
```

[check.py](check.py) extracts the actual generator function before and after the patches. [capture.cpp](capture.cpp) substitutes a five-bit subregister field and records ADD operands. It checks both halves of the eight-lane immediate, the XXXX bypass, three historical signatures, and equivalence to baseline on synthetic non-IVB and eight-byte controls. It does not execute EU code, model register allocation, validate region legality or build the complete Mesa translation unit.

Observed with GCC 14.2.0 and UBSan on Mesa fdf425f6, using two base offsets × two index offsets (0 and 16 bytes each) × four component selectors × 256 swizzles per variant.

| Variant | Exact operands | Index mismatches | Address mismatches |
|---|---:|---:|---:|
| 005 generator | 256/4096 | 3584 | 2048 |
| A | 4096/4096 | 0 | 0 |
| B | 256/4096 | 3584 | 2048 |
| A then B | 4096/4096 | 0 | 0 |

Mismatch columns overlap. The original passes precisely the zero-base-subregister, zero-index-subregister, X-selector slice across all 256 swizzles. These counts describe the synthetic grid only. They cannot estimate a game failure rate.

## Hardware discriminator

Use separate disposable trees based on IvyVK commit 17b0e1c and the [pinned Mesa recipe](../../BUILD.md). Save this research directory outside those trees. After applying the nine original patches and before configuring Meson, apply the selected research patch with `git apply --check` and `git apply` from the Mesa root. For AB apply A first. Keep 005, A, B and AB binaries, manifests and logs separate. Run ELK tests first. Never overwrite the system driver.

Build the fixture from this research checkout. Define [run_probe](../../../tests/README.md) in the same shell and set IVYVK_TEST_ICD to one checked absolute manifest at a time. Leave all experimental switches off. Run one command at a time and stop on timeout, reset, device loss, thermal trouble or unexpected Vulkan errors. Skip (77) means the feature or format is unavailable.

```sh
cd docs/research/indirect/gpu
sh build.sh
run_probe timeout 20s ./stages gs control
run_probe timeout 20s ./stages gs dynamic
run_probe timeout 20s ./stages tes control
run_probe timeout 20s ./stages tes dynamic
```

Each instance covers one of eight columns. Only the selected stage reads the 128-byte push block. Row zero checks a full upload. Row one replaces the final 16 bytes. Expect 32/32 words in each row. The switch control uses eight constant indices. The dynamic case uses the instance-derived index. Verify native shader dumps because optimization may transform either path. Record driver hash, stage, per-row totals, first mismatch, selected index region, immediate and native shader hash.

- If a control fails, investigate stage setup, data transport and push upload before interpreting dynamic results.
- If B alone repairs dynamic reads with the predicted V words, prioritize a stage-by-stage review of B. Check VS and TCS separately before widening coverage.
- If A changes a result, capture the register operands. With zero offsets and an X index, A should emit identical addresses.
- If only AB passes, inspect both operands and compare native instructions before attributing the result to either change.
- If V words appear but reads still fail, compare the emitted index region and base, then test a scalar per-component reference. Avoid inferring a hardware erratum from a packed word alone.

Local verification covered C compilation and linking, and Vulkan 1.2 shader compilation through libshaderc with the include expanded. SPIR-V inspection found eight constant push access chains per control and one variable chain per dynamic stage. The standalone glslangValidator/spirv-val build, full ELK compilation and GPU runs remain pending.
