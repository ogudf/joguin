#!/bin/sh
# Gera os cabeçalhos com os shaders: texto GLSL (OpenGL) e SPIR-V (Vulkan).
# uso: embed.sh glsl|spirv SAIDA arquivos...
set -eu
kind=$1 out=$2
shift 2
{
    echo "// gerado por tools/embed.sh"
    echo "#pragma once"
    for f in "$@"; do
        name=$(basename "$f" | tr . _)
        if [ "$kind" = glsl ]; then
            printf 'static const char* GLSL_%s = R"GLSL(' "$name"
            cat "$f"
            printf ')GLSL";\n'
        else
            echo "#include <cstdint>"
            printf 'static const uint32_t SPV_%s[] =\n' "$name"
            "${GLSLC:-glslc}" -std=450core -DVULKAN=100 -O -mfmt=c -o - "$f"
            echo ";"
        fi
    done
} > "$out.tmp"
mv "$out.tmp" "$out"
