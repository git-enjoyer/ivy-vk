# IvyVK

Experimental Mesa **HASVK** and **ELK** patch series for **Intel Ivy Bridge (Gen7 / HD Graphics 4000)** integrated graphics on Linux, focused on Vulkan compatibility, reproducible GPU validation, and legacy gaming.

> **Status:** Active research project. Accepted baseline is **Patch 005** pinned to `mesa-26.3.3` (`fdf425f62482414d8de33b623f2519819b5cb6a0`).
> **Pending validation:** The series now ends with 005a. All previously recorded hardware results apply to the earlier builds.
> IvyVK is an independent, AI-assisted project—not an official Mesa or Intel release, and not upstreamed.

---

## What It Changes

- **Touched components:** 7 files in `src/intel/vulkan_hasvk/` and 6 files in `src/intel/compiler/elk/` (vec4 cmod/DCE/liveness/constant fixes + unit tests).
- **Untouched:** System Mesa, OpenGL (Crocus), modern Intel ANV, Nouveau/NVK, DXVK, Wine, and Linux kernel drivers (`i915`).
- **Reference hardware:** Intel HD Graphics 4000 (Ivy Bridge GT2, PCI `8086:0166`), Linux Wayland + `i915`, native physical-device API **Vulkan 1.2.363**.

### Patch Series (`patches/series`)

| Patch | Purpose |
| --- | --- |
| [001](patches/ivyvk-001-experimental-border-color.patch) | Opt-in `VK_EXT_custom_border_color` (narrow format-specified float case) |
| [002](patches/ivyvk-002-immutable-int-border-probe.patch) | Lowering for opaque-white borders on eligible immutable 2D integer samplers (compute) |
| [003](patches/ivyvk-003-experimental-push256.patch) | Opt-in 256-byte push-constant limit (up from 128 bytes) |
| [003a](patches/ivyvk-003a-vs-push-indirect.patch) | Workaround for incorrect dynamic vec4 (VS/TCS/TES/GS) push-constant reads |
| [004](patches/ivyvk-004-experimental-shader-int64.patch) | Opt-in software `shaderInt64` lowering |
| [004b.2](patches/ivyvk-004b2-vec4-cmod.patch) | Fix ELK vec4 conditional-modifier propagation across differing writemasks |
| [004b.3](patches/ivyvk-004b3-vec4-dce.patch) | Fix ELK vec4 predicate liveness (intra- and inter-block) and null-destination writemasks |
| [004d](patches/ivyvk-004d-vec4-const-u64.patch) | Fix ELK vec4 64-bit constant deduplication (`u64` bitwise compare instead of `f64`) |
| [005](patches/ivyvk-005-pipeline-library.patch) | Opt-in standalone `VK_KHR_pipeline_library` rev 1 registration (no GPL creation/linking) |
| [005a](patches/ivyvk-005a-swizzle-accumulator.patch) | Candidate fix for integer swizzle isolation and ELK accumulator masks |

All six `IVYVK_EXPERIMENTAL_*` switches **default off**. The ELK fixes (including the accumulator change in `005a`) and internal push-constant plumbing (`003`) are always active in the built binary.

---

## Install Side-by-Side (No System Overwrite)

IvyVK is designed to live **outside** `/usr/lib` and `/usr/share/vulkan/icd.d` so system Mesa and package-manager updates are never touched.

### 1. Build the isolated driver

Follow the verified checksum, clone, patch, and Meson/Ninja commands in **[docs/BUILD.md](docs/BUILD.md#quick-start)** to produce:
- `build-ivyvk/src/intel/vulkan_hasvk/libvulkan_intel_hasvk.so`

### 2. Install into `~/.local/share/ivy-vk/`

Run from your Mesa build directory (`../mesa-ivyvk-build`):

```sh
(
set -eu
ivy_dir="$HOME/.local/share/ivy-vk"
mkdir -p "$ivy_dir/current" "$ivy_dir/cache" "$ivy_dir/backups"

# Stage on the destination filesystem to preserve existing mappings.
stage="$(mktemp -d "$ivy_dir/current/.stage.XXXXXX")"
trap 'rm -rf "$stage"' EXIT
lib=libvulkan_intel_hasvk.so
cp "build-ivyvk/src/intel/vulkan_hasvk/$lib" "$stage/$lib"

# Generate a standalone user ICD manifest pointing at the installed library
cat > "$stage/ivyvk_icd.x86_64.json" <<EOF
{
    "file_format_version": "1.0.0",
    "ICD": {
        "library_path": "$ivy_dir/current/libvulkan_intel_hasvk.so",
        "api_version": "1.2.363"
    }
}
EOF
mv -f "$stage/$lib" "$ivy_dir/current/$lib"
mv -f "$stage/ivyvk_icd.x86_64.json" "$ivy_dir/current/ivyvk_icd.x86_64.json"

# Smoke check (all experimental switches off)
env -u VK_ICD_FILENAMES -u VK_ADD_DRIVER_FILES \
    -u VK_LOADER_DRIVERS_SELECT -u VK_LOADER_DRIVERS_DISABLE \
    VK_DRIVER_FILES="$ivy_dir/current/ivyvk_icd.x86_64.json" \
    hasvk_report_vk_1_3_version=false MESA_SHADER_CACHE_DISABLE=true \
    IVYVK_EXPERIMENTAL_BORDER_COLOR=0 IVYVK_EXPERIMENTAL_INT_BORDER=0 \
    IVYVK_EXPERIMENTAL_PUSH256=0 IVYVK_EXPERIMENTAL_VS_PUSH_INDIRECT=0 \
    IVYVK_EXPERIMENTAL_INT64=0 IVYVK_EXPERIMENTAL_PIPELINE_LIBRARY=0 \
    timeout 20s vulkaninfo --summary
)
```

### 3. Run an app with IvyVK

Select the driver **per process** with `VK_DRIVER_FILES` and keep its shader cache isolated from stock Mesa:

```sh
VK_DRIVER_FILES="$HOME/.local/share/ivy-vk/current/ivyvk_icd.x86_64.json" \
MESA_SHADER_CACHE_DIR="$HOME/.local/share/ivy-vk/cache" \
IVYVK_EXPERIMENTAL_PUSH256=1 \
IVYVK_EXPERIMENTAL_VS_PUSH_INDIRECT=1 \
IVYVK_EXPERIMENTAL_INT64=1 \
your-app
```

> For DXVK 2.6.2 (through Wine), historical validation also tested `IVYVK_EXPERIMENTAL_INT_BORDER=1`, `IVYVK_EXPERIMENTAL_BORDER_COLOR=0`, and `hasvk_report_vk_1_3_version=true` (reporting override only). Always clear `$HOME/.local/share/ivy-vk/cache` after changing switches or rebuilding.

---

## Backup & Rollback

Restart the application with driver overrides cleared to use system Mesa. Running applications keep their existing driver mappings.

### Snapshot a known-good build before rebuilding

```sh
(
set -eu
ivy_dir="$HOME/.local/share/ivy-vk"
stamp="$(date +%Y%m%d-%H%M%S)"
mkdir -p "$ivy_dir/backups/$stamp"
cp -a "$ivy_dir/current/." "$ivy_dir/backups/$stamp/"
sha256sum "$ivy_dir/backups/$stamp/libvulkan_intel_hasvk.so" > "$ivy_dir/backups/$stamp/SHA256SUM"
)
```

### Roll back to a saved snapshot

```sh
(
set -eu
ivy_dir="$HOME/.local/share/ivy-vk"
snap="YYYYMMDD-HHMMSS"   # pick a folder from ~/.local/share/ivy-vk/backups/
stage="$(mktemp -d "$ivy_dir/current/.stage.XXXXXX")"
trap 'rm -rf "$stage"' EXIT
lib=libvulkan_intel_hasvk.so
sha256sum --check "$ivy_dir/backups/$snap/SHA256SUM"
cp "$ivy_dir/backups/$snap/$lib" "$stage/$lib"
mv -f "$stage/$lib" "$ivy_dir/current/$lib"
rm -rf "$ivy_dir/cache"/*
)
```

### Full uninstall

```sh
rm -rf "$HOME/.local/share/ivy-vk"
```

*(System packages, `/usr/share/vulkan/icd.d`, and stock Mesa shader caches remain completely intact.)*

---

## Limitations & Notes

- **Hard silicon limits:** Buffer device address (BDA) and descriptor indexing remain unavailable on Gen7, so unmodified DXVK 2.7+ and VKD3D-Proton are not supported.
- **No conformance or performance claims:** Full Vulkan CTS has not been run. Recorded probes pass 21 complete-pipeline cases (3,776 exact readback checks) on the accepted Patch 005 baseline; see [docs/VALIDATION.md](docs/VALIDATION.md).
- **Rolling distro updates (e.g., Arch Linux):** Package updates do not overwrite `~/.local/share/ivy-vk/`, though ABI changes in system libraries (`libdrm`, `libwayland-client`, `libdisplay-info`, `libstdc++`) may eventually require a rebuild. Rebuild against the new shared-library soname rather than symlinking an old soname. The pinned `mesa-26.3.3` base includes the upstream `vkCmdWaitEvents2` handling (`62deb4d`) and WSI swapchain image-type (`ab1c09b`) fixes introduced in Mesa 26.3.2.
- **Unpublished candidates:** Two separate experimental candidates (*VS signed-swizzle* and *VS-wide*) exist outside this repo and are **not** included in this accepted series (documented in [docs/VALIDATION.md](docs/VALIDATION.md#controlled-four-role-validation-2026-12-18)).

---

## Gaming Reality on HD Graphics 4000

- **Modern default Proton (DXVK 2.7+ / VKD3D-Proton):** Not supported. Gen7 lacks buffer device address and descriptor indexing; IvyVK does not change that.
- **Native Vulkan 1.2:** Best fit, with accepted Patch 005's opt-in switches (all default off): `IVYVK_EXPERIMENTAL_PUSH256`, `IVYVK_EXPERIMENTAL_VS_PUSH_INDIRECT`, `IVYVK_EXPERIMENTAL_INT64`. Broader game/emulator coverage and performance gains are unproven; the only recorded native-Vulkan gameplay is a 90-second Godot 4 Forward Mobile session on the unpublished `W` (VS-wide) candidate.
- **Legacy DXVK:** Historical D3D11 checks used earlier build 004b.3 with official DXVK 2.6.2 and `hasvk_report_vk_1_3_version=true` (reporting override only). DXVK 1.10.3, Sarek/forks and full Patch 005 DXVK play are not part of published validation.
- **Candidate caveat:** `W` is outside the accepted Patch 005 baseline and has an unresolved D3D11 `VK_ERROR_DEVICE_LOST`; it is not the reference IvyVK build.
- **Fallback:** For stubborn D3D9–D3D11 titles, Crocus OpenGL (`PROTON_USE_WINED3D=1`) remains an option; IvyVK leaves OpenGL untouched.

---

## Documentation

- [docs/BUILD.md](docs/BUILD.md) — dependencies, checksum verification, and isolated build recipe
- [docs/LIMITATIONS.md](docs/LIMITATIONS.md) — runtime switches, tested scope, and known limits
- [docs/VALIDATION.md](docs/VALIDATION.md) — GPU readback matrix, compiler tests, and validation history
- [tests/README.md](tests/README.md) — standalone Vulkan sampler and push-constant probes
- Research notes: [pipeline library](docs/research/005-pipeline-library.md) · [buffer device address](docs/research/006-buffer-device-address.md) · [descriptor indexing](docs/research/007-descriptor-indexing.md) · [IvyDXVK feasibility](docs/research/ivydxvk-001.md)

## Licensing

Original IvyVK patches, docs, and tests are MIT-licensed. Upstream [Mesa](https://gitlab.freedesktop.org/mesa/mesa) and [DXVK](https://github.com/doitsujin/dxvk) retain their own licenses. See [LICENSE](LICENSE) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
