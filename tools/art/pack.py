#!/usr/bin/env python3
"""Packs the pictures of Sam into one file for the NEX.

usage: tools/art/pack.py OUT WORK [zx7 command ...]

Each picture is 256x192, one byte for each pixel: six pages of 8K, as Layer 2
has them. Each page is packed by itself with zx7. OUT ends with a table that has
an entry of 6 bytes for each page: its place, as an offset from the end of OUT
(4 bytes, negative), and its packed length (2 bytes). WORK is a folder for the
pages, which zx7 packs."""
import os
import struct
import subprocess
import sys

from PIL import Image

NAMES = '0123456'       # 0 is the title, 1 to 6 are what the player wins
PAGE, LONGEST = 8192, 4096


def main():
    out, work, zx7 = sys.argv[1], sys.argv[2], sys.argv[3:]
    os.makedirs(work, exist_ok=True)
    palettes, files = {}, []
    for name in NAMES:
        im = Image.open(f'art/fox/{name}.png')
        if im.mode != 'P' or im.size != (256, 192):
            sys.exit(f'{name}.png is not an 8-bit palette PNG of 256x192')
        # The title has a palette of its own, and the six others share one.
        if palettes.setdefault(name == '0', im.getpalette()) != im.getpalette():
            sys.exit(f'{name}.png has another palette than 1.png')
        data = im.tobytes()
        for page in range(6):
            files.append(f'{name}{page}')
            with open(f'{work}/{files[-1]}', 'wb') as f:
                f.write(data[page * PAGE:(page + 1) * PAGE])
    subprocess.run([*zx7, 'sh', '-ec', f'for f in {" ".join(files)}; do z88dk-zx7 -f $f $f.zx7 > /dev/null; done'],
                   cwd=work, check=True)
    packed = [open(f'{work}/{f}.zx7', 'rb').read() for f in files]
    if max(map(len, packed)) > LONGEST:
        sys.exit(f'a packed page is longer than {LONGEST} bytes')
    size = sum(map(len, packed)) + 6 * len(packed)
    with open(out, 'wb') as f:
        for p in packed:
            f.write(p)
        at = -size
        for p in packed:
            f.write(struct.pack('<iH', at, len(p)))
            at += len(p)
    print(f'pictures: {size} bytes, longest page {max(map(len, packed))}')


main()
