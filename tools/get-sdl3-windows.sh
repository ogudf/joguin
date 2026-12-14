#!/bin/sh
# Baixa as bibliotecas oficiais da SDL3 para compilar a versão de Windows (MinGW).
set -eu
ver=${1:-3.4.12}
mkdir -p deps
curl -fL -o "deps/SDL3-$ver.tar.gz" "https://github.com/libsdl-org/SDL/releases/download/release-$ver/SDL3-devel-$ver-mingw.tar.gz"
tar -xzf "deps/SDL3-$ver.tar.gz" -C deps
rm "deps/SDL3-$ver.tar.gz"
rm -rf deps/SDL3-windows
mv "deps/SDL3-$ver" deps/SDL3-windows
