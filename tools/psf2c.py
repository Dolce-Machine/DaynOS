#!/usr/bin/env python3
"""Convertit une police console PSF1 (8xN) en tableau C indexé par code Latin-1 (0-255).

Usage : python3 tools/psf2c.py /usr/share/consolefonts/Lat15-VGA16.psf.gz > font.c
"""
import gzip
import struct
import sys

LICENCE = """\
/*
 * Police 8x16 générée par tools/psf2c.py depuis Lat15-VGA16.psf.gz (console-setup),
 * dérivée de u_vga16.bdf :
 *
 * Copyright (c) 2000, 2001 by Dmitry Bolkhovityanov.  All Rights Reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is fur-
 * nished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FIT-
 * NESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL THE
 * XFREE86 PROJECT BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
 * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CON-
 * NECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * Except as contained in this notice, the name of Dmitry Bolkhovityanov
 * shall not be used in advertising or otherwise to promote the sale, use
 * or other dealings in this Software without prior written authorization
 * from the Dmitry Bolkhovityanov.
 */
"""


def main(path):
    data = gzip.open(path).read() if path.endswith(".gz") else open(path, "rb").read()
    magic, mode, height = struct.unpack_from("<HBB", data, 0)
    if magic != 0x0436:
        sys.exit("pas une police PSF1")
    count = 512 if mode & 0x01 else 256
    glyphs = [data[4 + i * height: 4 + (i + 1) * height] for i in range(count)]

    # Table Unicode : pour chaque glyphe, des codes u16 terminés par 0xFFFF
    # (0xFFFE introduit des séquences composées, ignorées ici)
    table = {}
    if mode & 0x02:
        pos = 4 + count * height
        for g in range(count):
            in_seq = False
            while True:
                (u,) = struct.unpack_from("<H", data, pos)
                pos += 2
                if u == 0xFFFF:
                    break
                if u == 0xFFFE:
                    in_seq = True
                elif not in_seq and u < 256:
                    table.setdefault(u, g)
    else:
        table = {i: i for i in range(256)}

    vide = bytes(height)
    print(LICENCE)
    print('#include "font.h"\n')
    print(f"const uint8_t font_8x{height}[256][{height}] = {{")
    for cp in range(256):
        glyph = glyphs[table[cp]] if cp in table else vide
        octets = ", ".join(f"0x{b:02X}" for b in glyph)
        print(f"    {{{octets}}}, // 0x{cp:02X}")
    print("};")


if __name__ == "__main__":
    main(sys.argv[1])
