#!/bin/sh
set -eu
cd "$(dirname "$0")"
cc -std=c11 -O2 -Wall -Wextra probe.c -o probe -lvulkan
for shader in low128 full256 high128; do
    glslangValidator -V --target-env vulkan1.2 -o "$shader.spv" "$shader.comp"
    spirv-val --target-env vulkan1.2 "$shader.spv"
done
