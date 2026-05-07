#!/bin/bash
# Cross-compile TeamColorHitbox DLL from Linux using MinGW-w64
# Usage: ./build.sh

set -e

echo "Building TeamColorHitbox.dll (x86_64)..."

mkdir -p build
cd build

cmake .. \
    -DCMAKE_TOOLCHAIN_FILE=../toolchain-mingw64.cmake \
    -DCMAKE_BUILD_TYPE=Release

cmake --build . --config Release

echo ""
echo "Build complete: build/TeamColorHitbox.dll"
echo ""
echo "Usage:"
echo "  1. Open Lunar Client"
echo "  2. Join a game"
echo "  3. Inject TeamColorHitbox.dll using any DLL injector"
echo "  4. Controls:"
echo "     INSERT  - Toggle hitboxes on/off"
echo "     HOME    - Toggle through-walls"
echo "     END     - Toggle filled mode"
echo "     PGUP    - Increase line width"
echo "     PGDN    - Decrease line width"
echo "     DELETE  - Eject mod"
