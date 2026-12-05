# 007 — Descriptor indexing feasibility

**Deferred.** The assessment compared Patch 005 and the archived feature queries with Ivy Bridge IHD-OS Vols. 2 and 4, the [Vulkan specification](https://github.com/KhronosGroup/Vulkan-Docs/tree/560d4305e8a6466fa7d07c83ca09429e4d010ff9) and DXVK `v2.7` (`54e9c1baa2b57d848ec35089b93844550c6a6277`). There were no new renders, driver changes or performance measurements.

## Findings

- DXVK 2.7 requires a fixed 2,048-entry global sampler binding even in its ordinary descriptor-set backend. It uses a runtime descriptor array with partially bound, update-after-bind and update-unused-while-pending flags. The paths examined used indices uniform for the draw or dispatch; that does not remove its Vulkan feature requirements.
- The existing Ivy Bridge HASVK path addresses 16 samplers per stage and records sampler state and image/surface selections in command-buffer state. Submission-time relocations adjust existing addresses; they do not rematerialize descriptor contents or register a newly selected backing object.
- Intel documents a programmable sampler-state pointer. A larger sampler-only window is plausible in principle, but the Ivy Bridge driver and especially the ELK vec4 backend do not provide the required path. Extending sampler selection alone would not meet the broader Vulkan contract for images, buffers, nonuniform selection and lifetime/visibility.
- An inherited limit value does not establish that the descriptor indexing feature or its component bits work. The accepted driver leaves them disabled. Vulkan treats BDA and descriptor indexing independently; DXVK 2.7 requires both.

The related [IvyDXVK assessment](ivydxvk-001.md) considered conventional sampler bindings for a possible future compatibility profile. No branch or driver implementation followed from this assessment.
