#!/bin/bash
# Build LZ4DecompressionPS5.elf using ps5-payload-sdk

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# Find SDK - check multiple locations
if [ -z "$PS5_PAYLOAD_SDK" ]; then
    if [ -d "$SCRIPT_DIR/ps5-payload-sdk/ps5-payload-sdk" ]; then
        export PS5_PAYLOAD_SDK="$SCRIPT_DIR/ps5-payload-sdk/ps5-payload-sdk"
    elif [ -d "$SCRIPT_DIR/sdk" ]; then
        export PS5_PAYLOAD_SDK="$SCRIPT_DIR/sdk"
    else
        echo "ERROR: PS5_PAYLOAD_SDK not found"
        exit 1
    fi
fi

echo "======================================"
echo "  LZ4 Decompression ELF Builder"
echo "======================================"
echo ""
echo "SDK: $PS5_PAYLOAD_SDK"
echo "Toolchain: prospero-clang"
echo ""

# Verify toolchain exists
if [ ! -f "$PS5_PAYLOAD_SDK/toolchain/prospero.mk" ]; then
    echo "ERROR: prospero.mk not found at:"
    echo "  $PS5_PAYLOAD_SDK/toolchain/prospero.mk"
    exit 1
fi

cd "$SCRIPT_DIR"
make clean 2>/dev/null || true
echo "Building..."
make

if [ -f "LZ4DecompressionPS5.elf" ]; then
    SIZE=$(stat -c%s "LZ4DecompressionPS5.elf" 2>/dev/null || stat -f%z "LZ4DecompressionPS5.elf")
    echo ""
    echo "======================================"
    echo "✓ Build Successful!"
    echo "======================================"
    echo "Output: LZ4DecompressionPS5.elf ($SIZE bytes)"
    echo ""
else
    echo ""
    echo "✗ Build Failed"
    exit 1
fi
