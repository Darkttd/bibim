#!/usr/bin/env bash
# Build bin/Plugin/luac52, a 32-bit luac from the bundled Lua (extlibs/lua-5.2.4), for the
# CompileLuaScript recipe on Linux. Windows uses the prebuilt bin/Plugin/luac52.exe instead.
#
# The bytecode must be 32-bit because only 32-bit engines run it; 64-bit engines skip it and run the
# text source stored next to it. Built this way, luac writes the same bytecode as luac52.exe apart
# from the source file name. luac52.exe is an i386 MinGW GCC 4.8.1 build, which does floating-point
# math on the x87 unit; luac folds numeric constants at compile time (4.35 % 0.05 differs between x87
# and SSE), so this build pins x87 math with -mfpmath=387.
#
# Needs a C compiler that can build 32-bit programs: gcc and lib32-glibc on Arch, gcc-multilib on
# Debian/Ubuntu.
#
# Usage: tools/build-luac32.sh [C compiler]   (default: $CC, or cc; a single command without arguments)
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
cc=${1:-${CC:-cc}}
src="$root/extlibs/lua-5.2.4/src"
output="$root/bin/Plugin/luac52"

sources=()
for item in "$src"/*.c; do
    # lua.c is the standalone interpreter; luac.c has its own main.
    [ "$(basename "$item")" = lua.c ] || sources+=("$item")
done

if ! "$cc" -m32 -mfpmath=387 -O2 -DLUA_USE_POSIX -o "$output" "${sources[@]}" -lm; then
    echo "error: could not build a 32-bit luac with $cc -m32." >&2
    echo "Install 32-bit C libraries: lib32-glibc on Arch, gcc-multilib on Debian/Ubuntu." >&2
    exit 1
fi

echo "built $output"
"$output" -v
