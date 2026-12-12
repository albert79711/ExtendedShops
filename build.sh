#!/usr/bin/env bash
# Builds ExtendedShops.asi with MinGW-w64 (Linux, WSL or MSYS2).
#   Debian/Ubuntu: sudo apt install g++-mingw-w64-x86-64-posix
# Output: build/ExtendedShops.asi (goes to bin\plugins; with enable_plugin_watch = true in vise.ini it can be
# replaced while the game runs)
set -euo pipefail
cd "$(dirname "$0")"

CC="${CC:-x86_64-w64-mingw32-gcc-posix}"
CXX="${CXX:-x86_64-w64-mingw32-g++-posix}"
command -v "$CXX" >/dev/null 2>&1 || { CC=x86_64-w64-mingw32-gcc; CXX=x86_64-w64-mingw32-g++; }
STRIP="${STRIP:-x86_64-w64-mingw32-strip}"

mkdir -p build/obj

# MinHook (C) is compiled once and cached.
MH_OBJ=()
for src in third_party/minhook/src/hook.c third_party/minhook/src/buffer.c \
           third_party/minhook/src/trampoline.c third_party/minhook/src/hde/hde64.c; do
    obj="build/obj/mh_$(basename "${src%.c}").o"
    if [[ ! -f "$obj" || "$src" -nt "$obj" ]]; then
        "$CC" -O2 -w -Ithird_party/minhook/include -c "$src" -o "$obj"
    fi
    MH_OBJ+=("$obj")
done

"$CXX" -O2 -std=c++20 -Wall -Wextra -Wno-unused-parameter \
    -DWIN32_LEAN_AND_MEAN -DNOMINMAX -D_WIN32_WINNT=0x0A00 \
    -Isrc -Ithird_party/vise -Ithird_party/minhook/include \
    -shared -static -static-libgcc -static-libstdc++ \
    src/*.cpp "${MH_OBJ[@]}" \
    -o build/ExtendedShops.asi -lwindowscodecs -lole32 -luuid -lgdi32 -lwinhttp -lwinmm \
    -Wl,--kill-at
"$STRIP" build/ExtendedShops.asi
echo "built build/ExtendedShops.asi"
