#!/bin/sh
set -eu
cd "$(dirname "$0")"
cc -std=c11 -O2 -Wall -Wextra stages.c -o stages -lvulkan
compile() {
    output=$1
    shift
    glslangValidator -V --target-env vulkan1.2 -I. -o "$output" "$@"
    spirv-val --target-env vulkan1.2 "$output"
}
for file in strip.vert copy.frag pass.tesc; do
    compile "$file.spv" "$file"
done
for stage in geom tese; do
    compile "control.$stage.spv" -DCONTROL=1 "read.$stage"
    compile "dynamic.$stage.spv" "read.$stage"
done
