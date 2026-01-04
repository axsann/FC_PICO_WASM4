#!/usr/bin/env python3
"""
stl_to_c.py - STL → Arduino PROGMEM C コード変換

stl_converter.exe の Python 移植版
ArduinoGL 用の float 配列を生成

Usage:
    python stl_to_c.py <name>
    python stl_to_c.py <input.stl> <output.c>

Example:
    cd original_game/res
    python ../../scripts/stl_to_c.py mdl_player
    -> Reads mdl_player.stl
    -> Writes mdl_player.c
"""

import sys
import struct


def read_stl(filename: str) -> list:
    """
    Read binary STL file and return list of triangles.
    Each triangle is (v0, v1, v2) where each vertex is [x, y, z].
    """
    triangles = []

    with open(filename, 'rb') as f:
        # Read 80-byte header
        header = f.read(80)

        # Read triangle count
        count_data = f.read(4)
        if len(count_data) < 4:
            raise ValueError("Bad STL file: cannot read triangle count")

        count = struct.unpack('<I', count_data)[0]

        # Read each triangle
        for i in range(count):
            # Normal (12 bytes) - skip
            normal_data = f.read(12)
            if len(normal_data) < 12:
                raise ValueError(f"Bad STL file at triangle {i}: cannot read normal")

            # Vertex 1 (12 bytes)
            v0_data = f.read(12)
            if len(v0_data) < 12:
                raise ValueError(f"Bad STL file at triangle {i}: cannot read v0")
            v0 = list(struct.unpack('<fff', v0_data))

            # Vertex 2 (12 bytes)
            v1_data = f.read(12)
            if len(v1_data) < 12:
                raise ValueError(f"Bad STL file at triangle {i}: cannot read v1")
            v1 = list(struct.unpack('<fff', v1_data))

            # Vertex 3 (12 bytes)
            v2_data = f.read(12)
            if len(v2_data) < 12:
                raise ValueError(f"Bad STL file at triangle {i}: cannot read v2")
            v2 = list(struct.unpack('<fff', v2_data))

            # Attribute byte count (2 bytes) - skip
            attr_data = f.read(2)
            if len(attr_data) < 2:
                raise ValueError(f"Bad STL file at triangle {i}: cannot read attribute")

            triangles.append((v0, v1, v2))

    return triangles


def write_c_file(filename: str, triangles: list, name: str):
    """Write C file with PROGMEM float array."""
    name_upper = name.upper()
    float_count = len(triangles) * 9

    with open(filename, 'w') as f:
        # Comment
        f.write(f'/* {name_upper} */\n\n')

        # Array declaration
        f.write(f'const float {name_upper}[{float_count}] PROGMEM = {{\n')

        # Write vertex data (9 floats per triangle, 1 triangle per line)
        for i, (v0, v1, v2) in enumerate(triangles):
            values = []
            for v in [v0, v1, v2]:
                for val in v:
                    values.append(f'{val:f}f')

            if i == len(triangles) - 1:
                # Last line: no trailing comma
                f.write(' ' + ', '.join(values) + '\n')
            else:
                f.write(' ' + ', '.join(values) + ',\n')

        f.write(' };\n\n')

        # Define for triangle count
        f.write(f'#define DM_{name_upper} {len(triangles)}\n')


def main():
    if len(sys.argv) < 2:
        print(f"Usage: {sys.argv[0]} <name>", file=sys.stderr)
        print(f"       {sys.argv[0]} <input.stl> <output.c>", file=sys.stderr)
        print(f"Example: {sys.argv[0]} mdl_player", file=sys.stderr)
        return 1

    if len(sys.argv) == 2:
        # Single argument: use as base name
        name = sys.argv[1]
        stl_file = f"{name}.stl"
        c_file = f"{name}.c"
    else:
        # Two arguments: input and output files
        stl_file = sys.argv[1]
        c_file = sys.argv[2]
        # Extract name from output filename
        name = c_file.rsplit('.', 1)[0]
        if '/' in name:
            name = name.rsplit('/', 1)[1]

    try:
        triangles = read_stl(stl_file)
    except FileNotFoundError:
        print(f"Cannot open file {stl_file}", file=sys.stderr)
        return 1
    except ValueError as e:
        print(str(e), file=sys.stderr)
        return 1

    print(f"{len(triangles)}")

    write_c_file(c_file, triangles, name)

    return 0


if __name__ == '__main__':
    sys.exit(main())
