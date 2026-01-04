#!/usr/bin/env python3
"""
chr_to_c.py - CHR ファイル → C配列 変換

Bin2C.exe の Python 移植版
ファミコン CHR データを C の unsigned char 配列に変換

Usage:
    python chr_to_c.py <chr_file> <output_file> <array_name>

Example:
    cd original_game/res
    python ../../scripts/chr_to_c.py font.chr font.c _font
    -> const unsigned char _font[4096] = { ... };
"""

import sys


def bin_to_c(input_file: str, output_file: str, array_name: str):
    """Convert binary file to C unsigned char array."""
    # Read binary data
    with open(input_file, 'rb') as f:
        data = f.read()

    # Write C file
    with open(output_file, 'w') as f:
        f.write(f'const unsigned char {array_name}[{len(data)}] = {{\n')

        # Write bytes in rows (11 bytes per row like original)
        bytes_per_row = 11
        for i in range(0, len(data), bytes_per_row):
            chunk = data[i:i + bytes_per_row]
            hex_values = ', '.join(f'0x{b:02x}' for b in chunk)

            if i + bytes_per_row < len(data):
                f.write(f'\t{hex_values}, \n')
            else:
                # Last row
                f.write(f'\t{hex_values}\n')

        f.write('};\n')

    print(f"{len(data)}")


def main():
    if len(sys.argv) != 4:
        print(f"Usage: {sys.argv[0]} <binary_file> <output_file> <array_name>",
              file=sys.stderr)
        print(f"Example: {sys.argv[0]} font.chr font.c _font", file=sys.stderr)
        return 1

    input_file = sys.argv[1]
    output_file = sys.argv[2]
    array_name = sys.argv[3]

    try:
        bin_to_c(input_file, output_file, array_name)
    except FileNotFoundError:
        print(f"Cannot open file {input_file}", file=sys.stderr)
        return 1

    return 0


if __name__ == '__main__':
    sys.exit(main())
