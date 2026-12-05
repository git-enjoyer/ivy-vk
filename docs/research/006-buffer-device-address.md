# 006 — Buffer device address feasibility

**Deferred.** The assessment used the accepted Patch 005 source, archival feature queries, Intel Ivy Bridge public programming reference manuals, Linux v6.12 i915 source, the [Vulkan specification](https://github.com/KhronosGroup/Vulkan-Docs/tree/560d4305e8a6466fa7d07c83ca09429e4d010ff9) at version 1.4.363, and DXVK `v2.7` (`54e9c1baa2b57d848ec35089b93844550c6a6277`). It made no driver change or new runtime measurement.

## Findings

- Vulkan's 64-bit pointer representation can carry a nonzero, stable 32-bit GPU address; the width of the address space is not the central blocker. The base feature still needs correct lifetime, aliasing, dependent loads/stores and supported operations such as 32-bit atomic read-modify-write.
- Intel Ivy Bridge IHD-OS Vol. 4 Pt. 1, §§3.2 and 3.9, describes stateless DWORD reads and writes. The message allowlist does not establish a valid stateless integer atomic path. Bound surface atomics exist but require an appropriate address-to-surface mapping.
- HASVK uses relocations on Ivy Bridge. The inspected i915 paths do not establish stable application-visible GPU virtual addresses or residency for arbitrary shader pointer targets. The documented aliasing PPGTT model is at most 2 GiB and does not establish the usable runtime range.
- The ELK scalar physical-pointer path uses Broadwell-class A64 messages; the Ivy Bridge vec4 path has stateful SSBO handling but no equivalent global path. Software Int64 arithmetic solves neither address translation nor atomic memory operations.
- DXVK 2.7 requires base BDA and adds address usage for ordinary buffers. Its DXBC compiler emits `PhysicalStorageBuffer64`; the traced D3D11 UAV counter path loads a pushed pointer and uses a real 32-bit atomic increment or decrement. A stateless read/write-only path would be insufficient even for that use.

A stateful translation scheme would also need to preserve aliasing, synchronization, reachable allocation residency, correct stage behavior and usable capacities. No complete implementation was established. BDA, capture/replay and multi-device BDA remain disabled.
