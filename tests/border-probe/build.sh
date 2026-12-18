#!/bin/sh
set -eu
cd "$(dirname "$0")"
cc -std=c11 -O2 -Wall -Wextra probe.c -o probe -lvulkan -lm
for entry in float:0 uint:1 sint:2; do
  glslangValidator -V --target-env vulkan1.2 -DKIND="${entry#*:}" -o "${entry%:*}.spv" probe.comp
  spirv-val --target-env vulkan1.2 "${entry%:*}.spv"
done
