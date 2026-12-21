#!/usr/bin/env python3
"""Extract per-TU section start addresses from the linker map into
ref/tu_layout.txt (name text_start rodata_start). Run after a matching build."""
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
m = open(os.path.join(ROOT, "build", "slps_025.49.map")).read()
out = {}
for sec, addr, size, obj in re.findall(r"^ (\.text|\.rodata)\s+(0x[0-9a-f]+)\s+(0x[0-9a-f]+)\s+build/src/(\S+)\.o", m, re.M):
    if int(size, 16) or sec == ".text":
        out.setdefault(obj.replace("lib/", "", 1), {})[sec] = int(addr, 16)
with open(os.path.join(ROOT, "ref", "tu_layout.txt"), "w") as f:
    for name in sorted(out, key=lambda n: out[n].get(".text", 0)):
        d = out[name]
        f.write(f"{name} {d.get('.text', 0):08X} {d.get('.rodata', 0):08X}\n")
