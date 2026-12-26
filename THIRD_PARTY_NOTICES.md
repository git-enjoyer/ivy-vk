# Third-party notices

## Mesa HASVK and ELK

The patch series modifies [Mesa](https://gitlab.freedesktop.org/mesa/mesa) at tag `mesa-26.3.3`, commit `fdf425f62482414d8de33b623f2519819b5cb6a0`. This base includes the Mesa 26.3.2 upstream fixes for `vkCmdWaitEvents2` handling and WSI swapchain image type. Patch context, changed code derived from existing source and the ELK test context contain upstream Mesa material. See [Mesa's file-specific licensing policy](https://docs.mesa3d.org/license.html). The applied patches leave the original source-file notices intact.

The following paths are relative to the upstream Mesa tree. All 13 were checked at the pinned revision:

| Paths | Upstream notice |
| --- | --- |
| `src/intel/vulkan_hasvk/anv_descriptor_set.c`, `anv_device.c`, `anv_nir_apply_pipeline_layout.c`, `anv_pipeline.c`, `anv_private.h`, `genX_cmd_buffer.c`, `genX_state.c` (all under the same directory) | Copyright © 2015 Intel Corporation; MIT permission notice in each file |
| `src/intel/compiler/elk/elk_test_vec4_cmod_propagation.cpp`, `elk_vec4_cmod_propagation.cpp` | Copyright © 2015 Intel Corporation; `SPDX-License-Identifier: MIT` |
| `src/intel/compiler/elk/elk_test_vec4_dead_code_eliminate.cpp` | Copyright © 2018 Intel Corporation; `SPDX-License-Identifier: MIT` |
| `src/intel/compiler/elk/elk_vec4_dead_code_eliminate.cpp` | Copyright © 2014 Intel Corporation; `SPDX-License-Identifier: MIT` |
| `src/intel/compiler/elk/elk_vec4_live_variables.cpp` | Copyright © 2012 Intel Corporation; `SPDX-License-Identifier: MIT` |
| `src/intel/compiler/elk/elk_vec4_nir.cpp` | Copyright © 2015 Intel Corporation; `SPDX-License-Identifier: MIT` |

The affected HASVK files contain this MIT notice (the copyright line applies to those files; the ELK notices are listed above):

```text
Copyright © 2015 Intel Corporation

Permission is hereby granted, free of charge, to any person obtaining a
copy of this software and associated documentation files (the "Software"),
to deal in the Software without restriction, including without limitation
the rights to use, copy, modify, merge, publish, distribute, sublicense,
and/or sell copies of the Software, and to permit persons to whom the
Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice (including the next
paragraph) shall be included in all copies or substantial portions of the
Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
IN THE SOFTWARE.
```

Keep the applicable copyright and permission notices with any reused Mesa portions, including when redistributing patched source or redistributable builds. This review covers the files touched by the series; a compiled Mesa artifact may include other components with their own terms.

## Original material and references

- Original IvyVK contributions, documentation and authorized original test material are copyright (c) 2026 git-enjoyer and licensed under the [MIT License](LICENSE). The project maintainer confirmed authority to license those contributions. They were developed with AI assistance, local testing and human review.
- The standalone sampler and push-constant fixtures come from the corresponding original IvyVK probe directories. The project maintainer confirmed provenance and authority to redistribute the selected C files, shaders and build scripts. The ELK regression additions are distributed as part of the corresponding Mesa diffs with their upstream notices retained. Existing upstream material retains its applicable copyright and licensing terms.
- DXVK, Khronos Vulkan specifications and Intel hardware manuals are cited as references. No DXVK source, specifications, manual excerpts, proprietary fixtures or third-party binaries are bundled. Other standalone validation harnesses were left out pending a provenance and portability review.

IvyVK is independent of Mesa and Intel. Upstream names identify the software and hardware involved; they do not imply endorsement or acceptance.
