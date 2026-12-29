#!/usr/bin/env python3
"""Proves that nothing of the original is in the files that git takes, or in the NEX.

usage: tools/check_clean.py ORIGINAL [NEX ...]

It looks for every run of 16 bytes of the original, plain, inverted, and as one
byte for each pixel. Runs with fewer than 6 different bytes are left out: they
are in any file. It also names every picture file that git takes."""
import subprocess
import sys

RUN = 16


def runs(data):
    return {data[i:i + RUN] for i in range(len(data) - RUN + 1) if len(set(data[i:i + RUN])) >= 6}


def bits(data):
    """A file of one byte for each pixel, as bits: set where the byte's top bit is."""
    n = len(data) // 8 * 8
    top = bytes(b >> 7 for b in data[:n])
    return bytes(int.from_bytes(bytes([sum(top[i + k] << 7 - k for k in range(8))]), 'big') for i in range(0, n, 8))


def main():
    original = open(sys.argv[1], 'rb').read()
    wanted = runs(original) | runs(bytes(b ^ 255 for b in original))
    listed = subprocess.run(['git', 'ls-files', '-co', '--exclude-standard', '-z'], capture_output=True, check=True).stdout
    files = [f for f in listed.decode().split('\0') if f and not f.startswith('lib/')] + sys.argv[2:]
    bad = 0
    for f in files:
        data = open(f, 'rb').read()
        found = len(runs(data) & wanted) + len(runs(bits(data)) & wanted)
        if found:
            bad += 1
            print(f'{f}: {found} runs of the original')
        if f.lower().endswith(('.png', '.gif', '.jpg', '.bmp', '.scr', '.msk', '.nxi', '.tap', '.bin')):
            print('picture or data file:', f)
    print(f'{len(files)} files, {bad} with bytes of the original')
    sys.exit(bad > 0)


main()
