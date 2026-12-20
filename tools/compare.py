#!/usr/bin/env python3
"""Compare a rebuilt EXE with the reference; report first mismatches by function."""
import hashlib
import sys

built, ref = sys.argv[1:3]
a = open(built, "rb").read()
b = open(ref, "rb").read()
ha, hb = hashlib.sha1(a).hexdigest(), hashlib.sha1(b).hexdigest()
if a == b:
    print(f"OK: {built} matches {ref} (sha1 {hb})")
    sys.exit(0)
print(f"MISMATCH: built sha1 {ha} size {len(a):#x}; ref sha1 {hb} size {len(b):#x}")
diffs = [i for i in range(min(len(a), len(b))) if a[i] != b[i]]
print(f"{len(diffs)} differing bytes")
base = 0x80010100 - 0x800
for i in diffs[:16]:
    print(f"  off {i:#08x} vram {i + base:#010x}: built {a[i]:02x} ref {b[i]:02x}")
sys.exit(1)
