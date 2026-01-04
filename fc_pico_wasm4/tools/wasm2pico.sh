#!/bin/bash
#
# wasm2pico.sh - Convert WASM-4 cart to FC PICO native code
#
# Usage: ./wasm2pico.sh game.wasm
#
# Prerequisites:
#   - wasm2c (from WABT toolkit)
#   - Install: brew install wabt (macOS) or apt install wabt (Ubuntu)
#
# Output:
#   - cart.c  (game code)
#   - cart.h  (game header)
#
# After conversion, rebuild fc_pico_wasm4 in Arduino IDE.
#

set -e

if [ $# -lt 1 ]; then
    echo "Usage: $0 <game.wasm>"
    echo ""
    echo "Converts a WASM-4 cart (.wasm) to C code for FC PICO."
    echo ""
    echo "Prerequisites:"
    echo "  - wasm2c from WABT toolkit"
    echo "  - macOS: brew install wabt"
    echo "  - Ubuntu: sudo apt install wabt"
    exit 1
fi

INPUT_WASM="$1"
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
OUTPUT_DIR="$SCRIPT_DIR/.."

# Check if wasm2c is installed
if ! command -v wasm2c &> /dev/null; then
    echo "Error: wasm2c not found."
    echo "Install with: brew install wabt (macOS) or apt install wabt (Ubuntu)"
    exit 1
fi

# Check if input file exists
if [ ! -f "$INPUT_WASM" ]; then
    echo "Error: File not found: $INPUT_WASM"
    exit 1
fi

echo "Converting $INPUT_WASM to C..."

# Convert WASM to C
# --module-name=cart sets the prefix to w2c_cart_*
wasm2c "$INPUT_WASM" -o "$OUTPUT_DIR/cart.c" --module-name=cart

echo "Generated:"
echo "  - $OUTPUT_DIR/cart.c"
echo "  - $OUTPUT_DIR/cart.h"

# Post-process cart.c to fix Arduino compatibility issues
echo ""
echo "Post-processing for Arduino compatibility..."

# wasm2c uses wasm-rt.h, we have a modified version for embedded
# No changes needed - our wasm-rt.h is compatible
echo "  - Using embedded-compatible wasm-rt.h"

# Clean up backup files
rm -f "$OUTPUT_DIR/cart.c.bak" "$OUTPUT_DIR/cart.h.bak"

# Show size info
echo ""
echo "File sizes:"
ls -lh "$OUTPUT_DIR/cart.c" "$OUTPUT_DIR/cart.h" 2>/dev/null | awk '{print "  " $NF ": " $5}'

# Check wasm size
WASM_SIZE=$(stat -f%z "$INPUT_WASM" 2>/dev/null || stat -c%s "$INPUT_WASM" 2>/dev/null)
if [ -n "$WASM_SIZE" ]; then
    echo "  Original WASM: $WASM_SIZE bytes"
fi

echo ""
echo "Next steps:"
echo "  1. Open fc_pico_wasm4/wasm4_config.h"
echo "  2. Set WASM4_USE_WASM2C to 1"
echo "  3. Open fc_pico_wasm4/fc_pico_wasm4.ino in Arduino IDE"
echo "  4. Build and upload to FC PICO"
echo ""
echo "Note: The generated code requires:"
echo "  - wasm_rt.h    (minimal WASM runtime)"
echo "  - wasm4_glue.h (env function bindings)"
echo "  - wasm4_glue.cpp (env function implementations)"
echo ""
echo "Done!"
