#!/bin/bash
# Run automated tests for libkaossdj.
#
# Tests only need a C compiler and CMake; the ALSA backend is disabled so no
# libasound or KAOSS DJ hardware is required.

set -e

BUILD_DIR="build-tests"

echo "=========================================================="
echo "  libkaossdj Automated Test Suite"
echo "=========================================================="
echo ""

cmake -S . -B "$BUILD_DIR" \
    -DKAOSSDJ_BUILD_TESTS=ON \
    -DKAOSSDJ_BUILD_EXAMPLES=OFF \
    -DKAOSSDJ_BUILD_BACKEND=OFF >/dev/null
cmake --build "$BUILD_DIR" -j"$(nproc)" >/dev/null

PASSED=0
FAILED=0
for t in test_protocol test_audio; do
    if ./"$BUILD_DIR/$t"; then PASSED=$((PASSED+1)); else FAILED=$((FAILED+1)); fi
done
[ "$FAILED" -eq 0 ]
