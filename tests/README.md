# Standalone sampler and push-constant probes

These are source fixtures for the selected 001–003a cases in the [validation record](../docs/VALIDATION.md). They target Ivy Bridge GPUs (`8086:0152`, `0156`, `015a`, `0162`, `0166`, `016a`; reference hardware `8086:0166`) and refuse to run unless Vulkan selects exactly one matching Ivy Bridge physical device. Use the checked-in shader source and the matching fixture arguments below.

## Build and select an ICD

Dependencies: a C compiler, Vulkan loader development headers/library, `glslangValidator`, `spirv-val` and `timeout` from GNU coreutils. Build one fixture at a time from the repository root, for example:

```sh
sh tests/border-matrix/build.sh
```

Each `build.sh` produces a local host executable and SPIR-V files inside its fixture directory. Use a disposable working copy if you want to keep those outputs separate. The build scripts validate generated SPIR-V with `spirv-val --target-env vulkan1.2` and do not run Vulkan.

Before any GPU run, follow [the build guide](../docs/BUILD.md#build-and-select-the-local-driver) to check the selected manifest, driver and CPU temperature. Set `IVYVK_TEST_ICD` to the absolute path of the one checked ICD manifest for the current run. In a POSIX shell, define:

```sh
run_probe() (
    case "${IVYVK_TEST_ICD:-}" in
        /*) test -f "$IVYVK_TEST_ICD" || exit 2 ;;
        *)  printf '%s\n' 'Set IVYVK_TEST_ICD to an absolute ICD manifest path.' >&2
            exit 2 ;;
    esac
    env -u VK_ICD_FILENAMES -u VK_ADD_DRIVER_FILES \
        -u VK_LOADER_DRIVERS_SELECT -u VK_LOADER_DRIVERS_DISABLE \
        VK_DRIVER_FILES="$IVYVK_TEST_ICD" \
        hasvk_report_vk_1_3_version=false MESA_SHADER_CACHE_DISABLE=true \
        IVYVK_EXPERIMENTAL_BORDER_COLOR=0 IVYVK_EXPERIMENTAL_INT_BORDER=0 \
        IVYVK_EXPERIMENTAL_PUSH256=0 IVYVK_EXPERIMENTAL_VS_PUSH_INDIRECT=0 \
        IVYVK_EXPERIMENTAL_INT64=0 IVYVK_EXPERIMENTAL_PIPELINE_LIBRARY=0 \
        "$@"
)
```

For each command below, build first and run it inside the indicated fixture directory, with `IVYVK_TEST_ICD` selecting the experimental driver unless otherwise stated. Invoke one case at a time; stop on a timeout, device loss, a hang or instability. A signal, timeout, or Vulkan error is not an expected mismatch. These are small, headless readback fixtures; exit 0 means the reference comparison passed, exit 1 means a mismatch, and 77 means a deliberate skip when reported. They use five-second fence waits and assume the required formats, queue families and coherent host-visible memory are available.

## Border colors

In `tests/border-probe`:

```sh
run_probe timeout 20s ./probe float standard float.spv
run_probe IVYVK_EXPERIMENTAL_BORDER_COLOR=1 timeout 20s \
    ./probe float custom float.spv
```

The standard case is the stock control as well. The custom float case should skip with the switch off. Do not treat the other compiled variants of this probe as a supported custom integer test.

In `tests/border-matrix`:

```sh
run_probe timeout 20s ./probe-matrix float standard float.spv
run_probe IVYVK_EXPERIMENTAL_INT_BORDER=1 timeout 20s \
    ./probe-matrix uint standard uint.spv
run_probe IVYVK_EXPERIMENTAL_INT_BORDER=1 timeout 20s \
    ./probe-matrix sint standard sint.spv
```

The matrix uses four 2×2-image texels and four border coordinates per case. The float control also runs on stock HASVK. Compare the integer result lines with and without lowering when investigating the negative control; the matrix intentionally rejects `custom`.

## Push constants

In `tests/push256-probe`:

```sh
run_probe timeout 20s ./probe 0 128 low128.spv
run_probe IVYVK_EXPERIMENTAL_PUSH256=1 timeout 20s ./probe 0 256 full256.spv
run_probe IVYVK_EXPERIMENTAL_PUSH256=1 timeout 20s ./probe 128 128 high128.spv
```

In `tests/push256-graphics`:

```sh
run_probe IVYVK_EXPERIMENTAL_PUSH256=1 timeout 20s \
    ./probe vs 0 256 full256-vs.vert.spv full256-vs.frag.spv
run_probe IVYVK_EXPERIMENTAL_PUSH256=1 timeout 20s \
    ./probe fs 0 256 full256-fs.vert.spv full256-fs.frag.spv
```

For other static graphics ranges, use the matching `low128-*` shaders with `0 128`, or `high128-*` with `128 128`. Use the same `vs` or `fs` for both shader suffixes and the probe argument. Low 128 is the default-off and stock control.

In `tests/push256-dynamic`:

```sh
run_probe IVYVK_EXPERIMENTAL_PUSH256=1 timeout 20s ./compute 0 256 full256.comp.spv
run_probe IVYVK_EXPERIMENTAL_PUSH256=1 IVYVK_EXPERIMENTAL_VS_PUSH_INDIRECT=1 \
    timeout 20s ./graphics vs+fs 0 256 full256.vert.spv full256.frag.spv
run_probe IVYVK_EXPERIMENTAL_VS_PUSH_INDIRECT=1 timeout 20s \
    ./graphics vs+fs 0 128 low128.vert.spv low128.frag.spv
```

`graphics vs+fs` uses both vertex and fragment push accesses. Legacy `vs` and `fs` arguments warn and run the same combined case. `compute` only needs the larger-range switch when its range exceeds byte 128. For either executable use `128 128` with the matching `high128` shaders and enable the larger range. The low-range graphics case with the vertex workaround off is the historical expected mismatch on stock and on 004b.3. Static and dynamic push probes compare both a complete upload and a partial tail update.

## Candidate 005a checks

Build each fixture with its existing `build.sh` and use the `run_probe` function above. Run one command at a time in the named directory. These new cases have no recorded hardware results yet.

In `tests/border-matrix`, check missing components with an explicit ABGR view. R8 should return (1, 0, 0, R) and RG8 should return (1, 0, G, R). The four outside samples use 1 for each present channel. Repeat without the switch on stock and candidate drivers to compare default behavior, including any historical mismatches.

```sh
run_probe IVYVK_EXPERIMENTAL_INT_BORDER=1 timeout 20s ./probe-matrix uint standard uint.spv r8
run_probe IVYVK_EXPERIMENTAL_INT_BORDER=1 timeout 20s ./probe-matrix uint standard uint.spv rg8
run_probe IVYVK_EXPERIMENTAL_INT_BORDER=1 timeout 20s ./probe-matrix sint standard sint.spv r8
run_probe IVYVK_EXPERIMENTAL_INT_BORDER=1 timeout 20s ./probe-matrix sint standard sint.spv rg8
```

In `tests/push256-dynamic`, compare unsigned 64-bit addition, shifts and XOR against the CPU for both uploads. Use the specified 128-byte range with this shader.

```sh
run_probe IVYVK_EXPERIMENTAL_INT64=1 timeout 20s ./compute 0 128 int64.comp.spv --int64
```

In `tests/push256-graphics`, compare a complete pipeline with and without an empty library list. The second command enables the KHR extension and chains a zero-count library structure. Neither creates nor links a library.

```sh
run_probe timeout 20s ./probe vs 0 128 low128-vs.vert.spv low128-vs.frag.spv
run_probe IVYVK_EXPERIMENTAL_PIPELINE_LIBRARY=1 timeout 20s ./probe vs 0 128 low128-vs.vert.spv low128-vs.frag.spv --empty-library
```

For negative controls, repeat the `--int64` and `--empty-library` commands with their switches off. Expect skip (77) on IvyVK when the capability is absent. A skip with the switch enabled needs investigation.

## Other validation sources

The ELK vec4 unit tests live in [patch 004b.2](../patches/ivyvk-004b2-vec4-cmod.patch) and [patch 004b.3](../patches/ivyvk-004b3-vec4-dce.patch). The pinned Mesa tree defines `intel_compiler_elk_tests` under `-Dbuild-tests=true`; use a separate build configured for that target with the test dependencies. The release build recipe leaves that option off.

The focused checks above cover a subset of the historical Int64 and Patch 005 runs. The original full harnesses are unavailable in this import. Their historical results are summarized in [Validation](../docs/VALIDATION.md).
