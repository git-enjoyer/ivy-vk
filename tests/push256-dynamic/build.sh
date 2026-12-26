#!/bin/sh
set -eu
cd "$(dirname "$0")"
cc -std=c11 -O2 -Wall -Wextra compute.c -o compute -lvulkan
cc -std=c11 -O2 -Wall -Wextra graphics.c -o graphics -lvulkan
for f in *.comp *.vert *.frag; do
  glslangValidator -V --target-env vulkan1.2 "$f" -o "$f.spv"
  spirv-val --target-env vulkan1.2 "$f.spv"
done
