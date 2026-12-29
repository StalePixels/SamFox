#!/usr/bin/env python3
"""Checks docs/map.md's list, map.json, against the player's file.

check.py ORIGINAL     writes the fonts, cards, texts and tables to build/map/

It stops at the first thing that is wrong. An item of kind "private" is a photo:
this program counts its bytes and never unpacks it."""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', '..', 'build', 'map')
SIZE = 48286


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    data = open(sys.argv[1], 'rb').read()
    if len(data) != SIZE:
        sys.exit('this is not the right file')
    items = json.load(open(os.path.join(HERE, 'map.json')))
    os.makedirs(OUT, exist_ok=True)

    at = lambda a: 1660 + a - 0x4000
    byte = lambda a: data[at(a)]
    word = lambda a: byte(a) | byte(a + 1) << 8
    by_id = {}
    used = []
    for i in items:
        if i['id'] in by_id:
            sys.exit(f"{i['id']} is there twice")
        by_id[i['id']] = i
        for p in i['pieces']:
            if p['length'] < 1 or p['offset'] + p['length'] > SIZE:
                sys.exit(f"{i['id']} is outside the file")
            used.append((p['offset'], p['offset'] + p['length'], i['id']))
    used.sort()
    end = 0
    gaps = 0
    for first, last, name in used:
        if first < end:
            sys.exit(f'{name} starts inside the item before it')
        if first > end:
            print(f'in no item: {end}:{first - end}')
            gaps += 1
        end = last
    if end < SIZE:
        print(f'in no item: {end}:{SIZE - end}')

    def piece(i):
        p = i['pieces'][0]
        return data[p['offset']:p['offset'] + p['length']]

    # the blocks of the tape
    o = 0
    while o < SIZE:
        n = data[o] | data[o + 1] << 8
        x = 0
        for b in data[o + 2:o + 2 + n]:
            x ^= b
        if x:
            sys.exit(f'the tape block at {o} is damaged')
        o += 2 + n

    # the packed pictures: a count of bytes, no picture
    starts = {int(i['address'], 16): i for i in items if i['id'].startswith('photo/') and i['kind'] == 'private'}
    for k in range(6):
        a = word(0x5F33 + 2 * k)
        if a not in starts:
            sys.exit(f'picture {k + 1} starts at {a:04X}, which is no item')
        runs, src, dst = word(a), a + 2, 0
        while dst < 6144:
            if word(runs) == 0x4000 + dst + 1:
                dst += byte(src)
                src += 2
                runs += 2
            else:
                dst += 1
                src += 1
        last = a + starts[a]['pieces'][0]['length']
        if runs + 2 != last or not word(a) <= src <= word(a) + 8:
            sys.exit(f'picture {k + 1} does not end where the next item starts')

    with open(os.path.join(OUT, 'map.txt'), 'w') as out:
        # the chain of the action words
        a, k = 0xEADD, 0
        while True:
            if byte(a) != k:
                sys.exit(f'action {k} is not at {a:04X}')
            b = a + 3
            s = ''
            while byte(b):
                if byte(b) == 10:           # the next byte is a colour
                    b += 1
                    s += f'<colour {byte(b)}>'
                else:
                    s += chr(byte(b)) if 32 <= byte(b) < 127 else f'<{byte(b)}>'
                b += 1
            print('action', k, repr(s), file=out)
            if not word(a + 1):
                break
            if word(a + 1) != b + 1:
                sys.exit(f'action {k} does not end where the next one starts')
            a, k = word(a + 1), k + 1
        for i in items:
            if i['kind'] == 'text' and i['id'] != 'text/actions':
                print(i['id'], piece(i), file=out)
            if i['kind'] == 'table':
                print(i['id'], *piece(i), file=out)
            if i['kind'] == 'tune':
                t = piece(i)
                if t[-1] != 0x40 or 0x40 in t[:-1]:
                    sys.exit(f"{i['id']} does not end at its end mark")
                print(i['id'], len(t) - 1, 'notes:', *(b - 256 if b > 127 else b for b in t[:-1]), file=out)

    for i in items:
        if i['kind'] == 'bitmap':
            cells(piece(i), i['id'])
    print(f'{len(items)} items are right' + ('' if gaps else ', and every byte is in one'))


def cells(bits, name):
    """Cells of 8x8 pixels, 16 in a row, as a PBM picture."""
    n = len(bits) // 8
    rows = (n + 15) // 16
    page = bytearray(16 * 8 * rows)
    for c in range(n):
        for y in range(8):
            page[(c // 16 * 8 + y) * 16 + c % 16] = bits[c * 8 + y]
    with open(os.path.join(OUT, name.replace('/', '-') + '.pbm'), 'wb') as f:
        f.write(b'P4 128 %d\n' % (rows * 8) + bytes(b ^ 0xFF for b in page))


if __name__ == '__main__':
    main()
