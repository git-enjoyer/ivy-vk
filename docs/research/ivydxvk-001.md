# IvyDXVK 001 — Legacy compatibility feasibility

The assessment compared official DXVK [2.6.2](https://github.com/doitsujin/dxvk/releases/tag/v2.6.2) (`9d6f54a1ade20d1d27dd421024717a636f3d8c68`) and [2.7](https://github.com/doitsujin/dxvk/releases/tag/v2.7) (`54e9c1baa2b57d848ec35089b93844550c6a6277`). It used source inspection, release data and historical validation. No DXVK source was changed, compiled or run for the assessment. The x86-64 MinGW-w64 cross toolchain was unavailable in the observed environment.

## Retain DXVK 2.6.2 as the working control

Historical results on earlier IvyVK builds used the Vulkan 1.3 reporting override. Official DXVK 2.6.2 requests Vulkan 1.3 and generates SPIR-V 1.6 for DXBC, so those results do not prove native Vulkan 1.2 compatibility. The assessment preferred narrowly scoped backports for reproduced problems over moving to the 2.7 architecture. Short upstream revision `d1d897cf`, a guard for zero-length D3D11 buffer updates, was the first candidate; it was neither imported nor tested. Unmeasured renderer changes were deferred.

## A Vulkan 1.2 compatibility profile would be larger work

Conventional per-stage sampler descriptors could replace the global sampler array, and logical-address storage-buffer descriptors could replace pushed UAV counter addresses. Those choices require changes to shader generation, descriptor metadata and lifetime, internal shaders, extension dispatch and SPIR-V targets. Extension aliases in source are not proof that the required Vulkan 1.2 paths work through Wine.

Conventional sampler bindings fit the tested driver's 16-per-stage limit for the representative D3D stages. The complete descriptor layout is a separate problem: a legal feature-level 11_0 example with eight structured UAVs, eight individual counter bindings and 49 structured SRVs would need 65 SSBOs if lowered to storage buffers, exceeding the per-stage limit of 64. Reducing the counter slots does not by itself solve all legal resource mixes.

Patch 005's standalone library registration addresses one DXVK 2.7 requirement when enabled. It leaves [BDA](006-buffer-device-address.md), [descriptor indexing](007-descriptor-indexing.md) and the Vulkan 1.3 capability gap unresolved. No 2.7 legacy implementation is included.
