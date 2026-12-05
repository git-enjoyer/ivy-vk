#!/bin/sh
set -eu
cc -O2 probe-matrix.c -o probe-matrix -lvulkan -lm
for kind in float uint sint; do
    glslangValidator -V --target-env vulkan1.2 -o "$kind.spv" "$kind.comp"
    spirv-val --target-env vulkan1.2 "$kind.spv"
done
