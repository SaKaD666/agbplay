#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TARGET="${1:-linux64}"

build_one() {
    local tgt="$1"
    local build_dir="$SCRIPT_DIR/build-$tgt"
    local cmake_args=(
        -S "$SCRIPT_DIR"
        -B "$build_dir"
        -DCMAKE_BUILD_TYPE=RelWithDebInfo
        -DAGBPLAY_CORE_ONLY=ON
    )

    case "$tgt" in
        linux64)
            cmake_args+=(
                -DCMAKE_CXX_FLAGS_RELWITHDEBINFO="-O2 -g -DNDEBUG"
                -DCMAKE_C_FLAGS_RELWITHDEBINFO="-O2 -g -DNDEBUG"
            )
            ;;
        linux32)
            cmake_args+=(
                -DCMAKE_SYSTEM_PROCESSOR=i686
                -DCMAKE_CXX_FLAGS_RELWITHDEBINFO="-O2 -g -DNDEBUG -m32"
                -DCMAKE_C_FLAGS_RELWITHDEBINFO="-O2 -g -DNDEBUG -m32"
            )
            ;;
        win64)
            cmake_args+=(
                -DCMAKE_SYSTEM_NAME=Windows
                -DCMAKE_SYSTEM_PROCESSOR=x86_64
                -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc
                -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++
                -DCMAKE_CXX_FLAGS_RELWITHDEBINFO="-O2 -g -DNDEBUG"
                -DCMAKE_C_FLAGS_RELWITHDEBINFO="-O2 -g -DNDEBUG"
            )
            ;;
        win32)
            cmake_args+=(
                -DCMAKE_SYSTEM_NAME=Windows
                -DCMAKE_SYSTEM_PROCESSOR=i686
                -DCMAKE_C_COMPILER=i686-w64-mingw32-gcc
                -DCMAKE_CXX_COMPILER=i686-w64-mingw32-g++
                -DCMAKE_CXX_FLAGS_RELWITHDEBINFO="-O2 -g -DNDEBUG"
                -DCMAKE_C_FLAGS_RELWITHDEBINFO="-O2 -g -DNDEBUG"
            )
            ;;
        switch)
            local dkp="${DEVKITPRO:-/opt/devkitpro}"
            if [ ! -d "$dkp/devkitA64" ] && [ -d "$SCRIPT_DIR/../pokeemerald-sdl2pc/build/deps/switch/opt/devkitpro/devkitA64" ]; then
                dkp="$SCRIPT_DIR/../pokeemerald-sdl2pc/build/deps/switch/opt/devkitpro"
            fi
            cmake_args+=(
                -DCMAKE_SYSTEM_NAME=Generic
                -DCMAKE_SYSTEM_PROCESSOR=aarch64
                -DCMAKE_C_COMPILER="$dkp/devkitA64/bin/aarch64-none-elf-gcc"
                -DCMAKE_CXX_COMPILER="$dkp/devkitA64/bin/aarch64-none-elf-g++"
                -DCMAKE_CXX_FLAGS_RELWITHDEBINFO="-O2 -g -DNDEBUG -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE"
                -DCMAKE_C_FLAGS_RELWITHDEBINFO="-O2 -g -DNDEBUG -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE"
            )
            ;;
        *)
            echo "Unknown target: $tgt (use linux64|linux32|win64|win32|switch|all)" >&2
            exit 1
            ;;
    esac

    cmake "${cmake_args[@]}"
    cmake --build "$build_dir" --target agbplay -j"$(nproc)"
}

if [ "$TARGET" = "all" ]; then
    for t in linux64 linux32 win64 win32 switch; do
        build_one "$t"
    done
else
    build_one "$TARGET"
fi
