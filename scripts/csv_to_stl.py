#!/usr/bin/env python3
"""
csv_to_stl.py - 3D モデル CSV → STL + color header 変換

stl_maker.exe (Windows) の Python 移植版

Usage:
    python csv_to_stl.py <input_name> <output_name>

Example:
    python ./scripts/csv_to_stl.py mdl_player mdl_player
    -> Reads mdl_player.csv
    -> Writes mdl_player.stl and mdl_player_col.h
"""

import sys
import struct
import math
import re


def parse_float(s: str) -> float:
    """Parse float from string, handling tabs and whitespace."""
    # Remove tabs and whitespace, keep only numeric chars
    cleaned = re.sub(r'[^\d.\-+eE]', '', s.strip())
    if not cleaned or cleaned == '-' or cleaned == '.':
        return 0.0
    try:
        return float(cleaned)
    except ValueError:
        return 0.0


def rotation_matrix_x(angle_deg: float) -> list:
    """Create rotation matrix around X axis."""
    rad = math.radians(angle_deg)
    c, s = math.cos(rad), math.sin(rad)
    return [
        [1, 0, 0],
        [0, c, -s],
        [0, s, c]
    ]


def rotation_matrix_y(angle_deg: float) -> list:
    """Create rotation matrix around Y axis."""
    rad = math.radians(angle_deg)
    c, s = math.cos(rad), math.sin(rad)
    return [
        [c, 0, s],
        [0, 1, 0],
        [-s, 0, c]
    ]


def rotation_matrix_z(angle_deg: float) -> list:
    """Create rotation matrix around Z axis."""
    rad = math.radians(angle_deg)
    c, s = math.cos(rad), math.sin(rad)
    return [
        [c, -s, 0],
        [s, c, 0],
        [0, 0, 1]
    ]


def mat_mult(a: list, b: list) -> list:
    """Multiply two 3x3 matrices."""
    result = [[0, 0, 0], [0, 0, 0], [0, 0, 0]]
    for i in range(3):
        for j in range(3):
            for k in range(3):
                result[i][j] += a[i][k] * b[k][j]
    return result


def transform_vertex(v: list, scale: list, rot: list, mov: list) -> list:
    """Transform vertex by scale, rotation, and translation."""
    # Scale
    x = v[0] * scale[0]
    y = v[1] * scale[1]
    z = v[2] * scale[2]

    # Build rotation matrix (order: X, Y, Z as per disassembly)
    rx = rotation_matrix_x(rot[0])
    ry = rotation_matrix_y(rot[1])
    rz = rotation_matrix_z(rot[2])

    # Combined rotation: Rz * Ry * Rx (applied in reverse order)
    r = mat_mult(rz, mat_mult(ry, rx))

    # Apply rotation
    nx = r[0][0] * x + r[0][1] * y + r[0][2] * z
    ny = r[1][0] * x + r[1][1] * y + r[1][2] * z
    nz = r[2][0] * x + r[2][1] * y + r[2][2] * z

    # Translate
    return [nx + mov[0], ny + mov[1], nz + mov[2]]


def compute_normal(v0: list, v1: list, v2: list) -> list:
    """Compute normal vector for triangle (v0, v1, v2)."""
    # Edge vectors
    e1 = [v1[0] - v0[0], v1[1] - v0[1], v1[2] - v0[2]]
    e2 = [v2[0] - v0[0], v2[1] - v0[1], v2[2] - v0[2]]

    # Cross product
    nx = e1[1] * e2[2] - e1[2] * e2[1]
    ny = e1[2] * e2[0] - e1[0] * e2[2]
    nz = e1[0] * e2[1] - e1[1] * e2[0]

    # Normalize
    length = math.sqrt(nx * nx + ny * ny + nz * nz)
    if length > 0:
        nx /= length
        ny /= length
        nz /= length

    return [nx, ny, nz]


def conv_coldt(col: float, dither: float) -> int:
    """Convert color and dither values to color byte."""
    col_int = int(col) & 0x03
    dither_int = int(dither) & 0x1f
    return (dither_int << 2) | col_int


def process_csv_row(values: list) -> tuple:
    """
    Process one CSV row and generate triangles.

    Returns:
        (triangles, colors) where triangles is list of (normal, v0, v1, v2)
        and colors is list of color bytes
    """
    if len(values) < 29:
        return [], []

    # Parse vertices (indices 0-11)
    v0 = [values[0], values[1], values[2]]
    v1 = [values[3], values[4], values[5]]
    v2 = [values[6], values[7], values[8]]
    v3 = [values[9], values[10], values[11]]

    # Parse transformation (indices 12-20)
    scale = [values[12], values[13], values[14]]
    rot = [values[15], values[16], values[17]]
    mov = [values[18], values[19], values[20]]

    # Parse colors (indices 21-28)
    col_dither = [
        (values[21], values[22]),  # col1, dither1
        (values[23], values[24]),  # col2, dither2
        (values[25], values[26]),  # col3, dither3
        (values[27], values[28]),  # col4, dither4
    ]

    # Transform vertices
    tv0 = transform_vertex(v0, scale, rot, mov)
    tv1 = transform_vertex(v1, scale, rot, mov)
    tv2 = transform_vertex(v2, scale, rot, mov)
    tv3 = transform_vertex(v3, scale, rot, mov)

    # Triangle definitions (from disassembly analysis)
    # Triangle indices: (v_idx1, v_idx2, v_idx3, color_index)
    triangle_defs = [
        (0, 2, 1, 0),  # v0, v2, v1 -> col1
        (0, 1, 3, 1),  # v0, v1, v3 -> col2
        (1, 2, 3, 2),  # v1, v2, v3 -> col3
        (0, 3, 2, 3),  # v0, v3, v2 -> col4
    ]

    vertices = [tv0, tv1, tv2, tv3]
    triangles = []
    colors = []

    for v_idx1, v_idx2, v_idx3, col_idx in triangle_defs:
        col, dither = col_dither[col_idx]
        color_byte = conv_coldt(col, dither)

        # Only include triangle if color is non-zero
        if color_byte != 0:
            va = vertices[v_idx1]
            vb = vertices[v_idx2]
            vc = vertices[v_idx3]
            normal = compute_normal(va, vb, vc)
            triangles.append((normal, va, vb, vc))
            colors.append(color_byte)

    return triangles, colors


def write_stl(filename: str, all_triangles: list):
    """Write binary STL file."""
    with open(filename, 'wb') as f:
        # 80-byte header
        header = b'\x00' * 80
        f.write(header)

        # Number of triangles
        f.write(struct.pack('<I', len(all_triangles)))

        # Write each triangle
        for normal, v0, v1, v2 in all_triangles:
            # Normal vector
            f.write(struct.pack('<fff', normal[0], normal[1], normal[2]))
            # Vertex 1
            f.write(struct.pack('<fff', v0[0], v0[1], v0[2]))
            # Vertex 2
            f.write(struct.pack('<fff', v1[0], v1[1], v1[2]))
            # Vertex 3
            f.write(struct.pack('<fff', v2[0], v2[1], v2[2]))
            # Attribute byte count
            f.write(struct.pack('<H', 0))


def write_col_header(filename: str, colors: list, name: str):
    """Write color header file."""
    with open(filename, 'w') as f:
        f.write(f'const unsigned char {name}_col[] ={{\n')

        # Write colors in rows
        for i, color in enumerate(colors):
            if i > 0:
                f.write(',')
            f.write(f'0x{color:02x}')

        f.write(',\n};\n')


def main():
    if len(sys.argv) < 3:
        print(f"Usage: {sys.argv[0]} <input_name> <output_name>", file=sys.stderr)
        print(f"Example: {sys.argv[0]} mdl_player mdl_player", file=sys.stderr)
        return 1

    input_name = sys.argv[1]
    output_name = sys.argv[2]

    csv_file = f"{input_name}.csv"
    stl_file = f"{output_name}.stl"
    col_file = f"{output_name}_col.h"

    # Read and process CSV
    all_triangles = []
    all_colors = []

    try:
        with open(csv_file, 'r', encoding='utf-8') as f:
            lines = f.readlines()
    except FileNotFoundError:
        print(f"Cannot open file {csv_file}", file=sys.stderr)
        return 1

    # Skip header line
    for line_num, line in enumerate(lines[1:], start=2):
        line = line.strip()
        if not line:
            continue

        # Parse CSV values
        parts = line.split(',')
        values = [parse_float(p) for p in parts]

        triangles, colors = process_csv_row(values)
        all_triangles.extend(triangles)
        all_colors.extend(colors)

    print(f"{len(all_triangles)}")

    # Write output files
    write_stl(stl_file, all_triangles)
    write_col_header(col_file, all_colors, output_name)

    return 0


if __name__ == '__main__':
    sys.exit(main())
