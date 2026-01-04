#!/bin/bash
# Build script for gl3d WebAssembly module
# Requires Emscripten SDK (emsdk) to be installed and activated

set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$SCRIPT_DIR"

# Check if emcc is available
if ! command -v emcc &> /dev/null; then
    echo "Error: Emscripten (emcc) not found."
    echo "Please install and activate Emscripten SDK:"
    echo "  git clone https://github.com/emscripten-core/emsdk.git"
    echo "  cd emsdk"
    echo "  ./emsdk install latest"
    echo "  ./emsdk activate latest"
    echo "  source ./emsdk_env.sh"
    exit 1
fi

echo "Building gl3d.wasm..."

# Compile to WebAssembly
emcc \
    -O2 \
    -s WASM=1 \
    -s MODULARIZE=1 \
    -s EXPORT_NAME="createGL3D" \
    -s EXPORTED_FUNCTIONS="[ \
        '_gl3d_init', \
        '_gl3d_set_perspective', \
        '_gl3d_set_light', \
        '_gl3d_set_camera', \
        '_gl3d_begin_frame', \
        '_gl3d_get_framebuffer', \
        '_gl3d_get_zbuffer', \
        '_gl3d_get_width', \
        '_gl3d_get_height', \
        '_gl3d_draw_cube', \
        '_gl3d_draw_point', \
        '_gl3d_draw_model', \
        '_gl3d_draw_sprite16', \
        '_gl3d_draw_sprite8', \
        '_gl3d_set_dither', \
        '_gl3d_game_to_world_x', \
        '_gl3d_game_to_world_z', \
        '_gl3d_copy_to_framebuffer', \
        '_gl3d_copy_from_framebuffer', \
        '_malloc', \
        '_free' \
    ]" \
    -s EXPORTED_RUNTIME_METHODS="['ccall', 'cwrap', 'getValue', 'setValue', 'HEAPU8', 'HEAPF32']" \
    -s ALLOW_MEMORY_GROWTH=1 \
    -s INITIAL_MEMORY=2097152 \
    -s STACK_SIZE=65536 \
    -s NO_EXIT_RUNTIME=1 \
    -I. \
    Canvas.cpp \
    ArduinoGL.cpp \
    Obj3d.cpp \
    gl3d_api.cpp \
    -o ../gl3d.js

echo "Build complete: gl3d.js and gl3d.wasm"
echo ""
echo "Files generated:"
ls -la ../gl3d.js ../gl3d.wasm 2>/dev/null || echo "(not yet generated)"
