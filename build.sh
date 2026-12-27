#!/bin/sh
# Builds AppRecipes.Christmas.asi and its test. The 32-bit clang of llvm-mingw must be in PATH.
set -e
cd "$(dirname "$0")"
i686-w64-mingw32-clang -O2 -Wall -Wextra -Werror -shared -static -s -o AppRecipes.Christmas.asi christmas.c
i686-w64-mingw32-clang -O1 -Wall -Wextra -static -o test_christmas.exe test_christmas.c
