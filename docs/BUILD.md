# Isolated HASVK build

**Verified:** Mesa tag `mesa-26.3.3` resolves to `fdf425f62482414d8de33b623f2519819b5cb6a0`. The series through 005 applies cleanly against that commit with no patch changes, and the base includes the Mesa 26.3.2 upstream fixes for `vkCmdWaitEvents2` handling (`62deb4d`) and WSI swapchain image type (`ab1c09b`). On 2026-12-26 a fresh clone, the ELK unit-test build (44/44 passing), the release HASVK build below and the bounded GPU probes (10/10 passing) were verified; see [Validation](VALIDATION.md). Toolchain and dependency changes can alter the output.

The quick start also applies the pending 005a patch. Its ELK and GPU checks still need a local run. To reproduce the earlier baseline, check out `17b0e1c` before following these steps.

## Quick start

Run from the publication repository root on a Linux x86-64 host with the [dependencies](#dependencies) installed. The commands are POSIX-shell and distribution-neutral; package names vary between Unix-like systems, so use your platform's equivalents if needed. The built HASVK driver runs only on Linux with the i915 kernel driver on supported Ivy Bridge hardware.

```sh
(
set -eu
repo="$(pwd -P)"
mesa_tree="$(pwd -P)/../mesa-ivyvk-build"
base=fdf425f62482414d8de33b623f2519819b5cb6a0

# Verify checksums and create a separate pinned Mesa tree.
(cd "$repo/patches" && sha256sum --strict -c SHA256SUMS)
test ! -e "$mesa_tree" && test ! -L "$mesa_tree"
git clone --branch mesa-26.3.3 --depth 1 \
    https://gitlab.freedesktop.org/mesa/mesa.git "$mesa_tree"
cd "$mesa_tree"
test "$(git rev-parse HEAD)" = "$base"
test "$(git rev-parse 'refs/tags/mesa-26.3.3^{commit}')" = "$base"
test -z "$(git status --porcelain)"

# Apply the patch series.
while IFS= read -r patch; do
    git apply --check -- "$repo/patches/$patch"
    git apply -- "$repo/patches/$patch"
done < "$repo/patches/series"
git diff --check

# Build release HASVK and its development ICD manifest.
meson setup build-ivyvk --buildtype=release \
    -Dvulkan-drivers=intel_hasvk -Dgallium-drivers= \
    -Dplatforms=x11,wayland -Dglx=disabled -Degl=disabled -Dgbm=disabled \
    -Dllvm=enabled -Dbuild-tests=false
ninja -C build-ivyvk -j1 \
    src/intel/vulkan_hasvk/libvulkan_intel_hasvk.so \
    src/intel/vulkan_hasvk/intel_hasvk_devenv_icd.x86_64.json

# Select only this driver for a bounded smoke check.
driver_dir="$(pwd -P)/build-ivyvk/src/intel/vulkan_hasvk"
ivyvk_icd="$driver_dir/intel_hasvk_devenv_icd.x86_64.json"
cat "$ivyvk_icd"
sha256sum "$driver_dir/libvulkan_intel_hasvk.so"
env -u VK_ICD_FILENAMES -u VK_ADD_DRIVER_FILES \
    -u VK_LOADER_DRIVERS_SELECT -u VK_LOADER_DRIVERS_DISABLE \
    VK_DRIVER_FILES="$ivyvk_icd" \
    hasvk_report_vk_1_3_version=false MESA_SHADER_CACHE_DISABLE=true \
    IVYVK_EXPERIMENTAL_BORDER_COLOR=0 IVYVK_EXPERIMENTAL_INT_BORDER=0 \
    IVYVK_EXPERIMENTAL_PUSH256=0 IVYVK_EXPERIMENTAL_VS_PUSH_INDIRECT=0 \
    IVYVK_EXPERIMENTAL_INT64=0 IVYVK_EXPERIMENTAL_PIPELINE_LIBRARY=0 \
    timeout 20s vulkaninfo --summary
)
```

Confirm that `vulkaninfo` identifies the Intel HD Graphics 4000 and physical-device API 1.2.363. All experiment switches default off; to try a feature, set the relevant `IVYVK_EXPERIMENTAL_*` variable for a probe from [tests/README.md](../tests/README.md). The detailed sections below explain each check, and the verification caveats above apply.

## Dependencies

Use a Linux C/C++ toolchain, Git, Meson ≥1.5, Ninja, `pkg-config`, Python ≥3.10 with Mako, PyYAML and `packaging`, plus Flex and Bison. The recorded build detected development files for libdrm, zlib, zstd, expat, libdisplay-info, libudev, libelf and libunwind; LLVM and the LLVM/SPIR-V translator; SPIRV-Tools; Lua 5.4; Wayland, its scanner and protocol definitions; and the X11/XCB WSI libraries (X11-XCB, DRI3, Present, RandR, XFixes, keysyms and xshmfence). Some dependencies are optional or chosen by Meson's auto-detection. Use the development headers appropriate to your distribution and consult [Mesa's build documentation](https://docs.mesa3d.org/meson.html) for the applicable requirements. The recorded 2026-12-26 build used libdisplay-info 0.4.0 (`libdisplay-info.so.4`). After a system library update that changes a shared-library soname, rebuild the driver against the new library instead of symlinking an old soname. Runtime inspection uses the Vulkan loader and `vulkaninfo`; the packaged probes list their extra dependencies in [tests/README.md](../tests/README.md).

## Check and apply the series

Run in a POSIX shell from the publication repository root. Set `mesa_tree` to an unused directory outside both the publication repository and any existing Mesa checkout. These commands create a separate source tree.

```sh
(
set -eu
patch_dir="$(pwd -P)/patches"
mesa_tree="$(pwd -P)/../mesa-ivyvk-build"
base=fdf425f62482414d8de33b623f2519819b5cb6a0

(cd "$patch_dir" && sha256sum --strict -c SHA256SUMS)
test ! -e "$mesa_tree" && test ! -L "$mesa_tree" || exit 1
git clone --branch mesa-26.3.3 --depth 1 \
    https://gitlab.freedesktop.org/mesa/mesa.git "$mesa_tree"
cd "$mesa_tree"
test "$(git rev-parse HEAD)" = "$base"
test "$(git rev-parse 'refs/tags/mesa-26.3.3^{commit}')" = "$base"
test -z "$(git status --porcelain)"

while IFS= read -r patch; do
    git apply --check -- "$patch_dir/$patch"
    git apply -- "$patch_dir/$patch"
done < "$patch_dir/series"
git diff --check
)
```

The order is 001, 002, 003, 003a, 004, 004b.2, 004b.3, 004d, 005. For a true stock control, use an unmodified HASVK from a separate build or the distribution's existing HASVK ICD.

## Build and select the local driver

From the separate Mesa source tree, configure and build the library and Mesa's generated development ICD manifest (target name below is for x86-64):

```sh
meson setup build-ivyvk --buildtype=release \
    -Dvulkan-drivers=intel_hasvk -Dgallium-drivers= \
    -Dplatforms=x11,wayland -Dglx=disabled -Degl=disabled -Dgbm=disabled \
    -Dllvm=enabled -Dbuild-tests=false
ninja -C build-ivyvk -j1 \
    src/intel/vulkan_hasvk/libvulkan_intel_hasvk.so \
    src/intel/vulkan_hasvk/intel_hasvk_devenv_icd.x86_64.json
```

No installation step is needed. Leave existing system libraries and ICD manifests alone. Keep each stock or experimental library and manifest separate. Check the development manifest's `library_path` and hash the target before testing:

```sh
driver_dir="$(pwd -P)/build-ivyvk/src/intel/vulkan_hasvk"
ivyvk_icd="$driver_dir/intel_hasvk_devenv_icd.x86_64.json"
cat "$ivyvk_icd"
sha256sum "$driver_dir/libvulkan_intel_hasvk.so"
env -u VK_ICD_FILENAMES -u VK_ADD_DRIVER_FILES \
    -u VK_LOADER_DRIVERS_SELECT -u VK_LOADER_DRIVERS_DISABLE \
    VK_DRIVER_FILES="$ivyvk_icd" \
    hasvk_report_vk_1_3_version=false MESA_SHADER_CACHE_DISABLE=true \
    IVYVK_EXPERIMENTAL_BORDER_COLOR=0 IVYVK_EXPERIMENTAL_INT_BORDER=0 \
    IVYVK_EXPERIMENTAL_PUSH256=0 IVYVK_EXPERIMENTAL_VS_PUSH_INDIRECT=0 \
    IVYVK_EXPERIMENTAL_INT64=0 IVYVK_EXPERIMENTAL_PIPELINE_LIBRARY=0 \
    timeout 20s vulkaninfo --summary
```

Check the physical-device API and GPU ID in the output. The API field in the manifest is a loader setting, not the physical-device capability. Keep shader caches isolated when comparing different binaries or experiment settings; the correctness probes disabled Mesa's disk shader cache.

For future authorized builds and GPU tests, monitor CPU package temperature. Start intensive work at or below 80°C, use one Ninja job, bound GPU runs and fence waits, and stop at 90°C or immediately on a hang, device loss or instability.
