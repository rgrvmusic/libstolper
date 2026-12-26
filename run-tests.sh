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

./"$BUILD_DIR/test_protocol"
