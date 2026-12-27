#!/bin/sh
# shaders.sh OUT: the shared HLSL as GLSL ES 3.2, all in OUT/glsl.h. Needs glslang and spirv-cross.
set -e
cd "$(dirname "$0")"; O=${1:?folder}; mkdir -p "$O"; export O
clang++ -std=c++17 -o "$O/gen" shadergen.cpp
"$O/gen" "$O"
# Vertex shaders turn y around, and have places of their own for the constants, which Windows sets apart from those of the pixel shader.
ls "$O" | sed -n 's/\.hlsl$//p' | xargs -P ${JOBS:-8} -n1 sh -c 'S=${0##*.}; T=${0%.*}; E=${T#*.}
glslang -D -V --quiet --aml --amb -S $S -e $E --source-entrypoint $E -o "$O/$0.spv" "$O/$0.hlsl" >"$O/$0.log" 2>&1 || { echo "$0: $(grep -m2 ERROR "$O/$0.log")"; exit 1; }
F=; V=x; [ $S = vert ] && F=--flip-vert-y && V=
spirv-cross "$O/$0.spv" --es --version 320 $F --output "$O/$0.es" 2>>"$O/$0.log" || { echo "$0: cross $(tail -1 "$O/$0.log")"; exit 1; }
sed "s/, rgba32f) uniform writeonly/, rgba8) uniform writeonly/;s/${V}binding = 0, std140) uniform Frame/binding = 4, std140) uniform VFrame/;s/${V}binding = 1, std140) uniform C/binding = 5, std140) uniform VC/" "$O/$0.es" >"$O/$0.glsl"'
{ echo '// made by shaders.sh from native/shaders.hlsl.h'; echo '#pragma once'; echo 'static const struct{const char*name,*src;}GLSL[]={'; for f in "$O"/*.glsl; do n=$(basename "$f" .glsl); printf '{"%s",R"GL(' "$n"; cat "$f"; echo ')GL"},'; done; echo '};'; } > "$O/glsl.h"
