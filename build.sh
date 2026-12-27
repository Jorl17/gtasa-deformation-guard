#!/bin/sh
# Build AppRecipes.DeformationGuard.asi. Put the bin folder of llvm-mingw (i686) in PATH first.
set -e
cd "$(dirname "$0")"
i686-w64-mingw32-clang++ -std=c++17 -O2 -msse2 -mstackrealign -Wall -Wextra -fno-exceptions -fno-rtti -shared -static -s \
    -o AppRecipes.DeformationGuard.asi plugin.cpp guard.cpp
