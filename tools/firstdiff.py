#!/usr/bin/env python3
"""Print the first differing functions between build/SLPS_025.49 and the
original, in text order (game + libs)."""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
a = open(os.path.join(ROOT, "build", "SLPS_025.49"), "rb").read()
b = open(os.path.join(ROOT, "iso", "SLPS_025.49"), "rb").read()
n = int(sys.argv[1]) if len(sys.argv) > 1 else 5
shown = 0
for line in open(os.path.join(ROOT, "funcs.txt")):
    name, v, s = line.split()
    v, s = int(v, 16), int(s, 16)
    off = v - 0x80010100 + 0x800
    if a[off:off + s] != b[off:off + s]:
        i = next(k for k in range(s) if a[off + k] != b[off + k])
        print(f"{name} {v:08X} size {s:X}: first diff at +{i:X}")
        shown += 1
        if shown >= n:
            break
