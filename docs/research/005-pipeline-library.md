# 005 — Standalone pipeline library feasibility

This assessment predated Patch 005. The references were Mesa `mesa-26.3.1` with the accepted 004b.3 changes and DXVK `v2.7` (`54e9c1baa2b57d848ec35089b93844550c6a6277`).

## Outcome

[`VK_KHR_pipeline_library`](https://docs.vulkan.org/refpages/latest/refpages/source/VK_KHR_pipeline_library.html) revision 1 defines shared library structures and flags. Standalone use adds no feature struct or commands and does not specify how to create a library; separate extensions define that behavior. A complete graphics pipeline can carry a `VkPipelineLibraryCreateInfoKHR` with zero entries and no library-creation bit.

Mesa's generated device-extension table already knows the name and revision. The common device-creation path checks the registered name. Its graphics-state helper treats an empty list as complete state, which HASVK compiles through its existing pipeline path. The recommendation was to register the one name on Ivy Bridge, disabled by default, using an exact comparison with `1`. No change to code generation or a pipeline creation path was proposed. [The accepted patch](../../patches/ivyvk-005-pipeline-library.patch) and [focused runtime validation](../VALIDATION.md#final-accepted-patch-005) record the result.

## DXVK boundary

DXVK 2.7 requires the KHR name for adapter suitability. Graphics-library creation and linking are guarded independently by `VK_EXT_graphics_pipeline_library` and its feature checks. Without those, DXVK can take its complete-pipeline path on an otherwise suitable device. Ivy Bridge still does not satisfy its [buffer device address](006-buffer-device-address.md) and [descriptor indexing](007-descriptor-indexing.md) requirements. Patch 005 does not enable graphics pipeline libraries, ray tracing or shader enqueue. The assessment used source and specification inspection; no DXVK startup was validated.
