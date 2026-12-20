#!/usr/bin/env python3
"""List rodata/data symbols in address order with the functions referencing them.
Used to infer translation-unit boundaries."""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import funcs  # noqa: E402

lo = int(sys.argv[1], 16) if len(sys.argv) > 1 else 0x80010100
hi = int(sys.argv[2], 16) if len(sys.argv) > 2 else 0x8001164C
refs = {}
for f in funcs.parse(os.path.join(ROOT, "asm", "1D4C.s")):
    for l in f["lines"]:
        for m in re.finditer(r"\b(?:D|jtbl)_([0-9A-F]{8})", l):
            a = int(m.group(1), 16)
            if lo <= a < hi:
                refs.setdefault(a, set()).add(f["vram"])
for a in sorted(refs):
    fs = sorted(refs[a])
    print(f"{a:08X}  " + " ".join(f"{x:08X}" for x in fs))
