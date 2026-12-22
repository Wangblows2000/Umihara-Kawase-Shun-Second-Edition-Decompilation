#!/usr/bin/env python3
"""Refresh the reference tables for tools/fdiff.py from a matching build:
ref/tu_layout.txt (source file, start of its code, start of its constants) and
ref/syms.txt (address, type and name of every global symbol)."""
import os
import re
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
m = open(os.path.join(ROOT, "build", "slps_025.49.map")).read()
out = {}
for sec, addr, size, obj in re.findall(r"^ (\.text|\.rodata)\s+(0x[0-9a-f]+)\s+(0x[0-9a-f]+)\s+build/src/(\S+)\.o", m, re.M):
    if int(size, 16) or sec == ".text":
        out.setdefault(obj.removeprefix("lib/"), {})[sec] = int(addr, 16)
with open(os.path.join(ROOT, "ref", "tu_layout.txt"), "w") as f:
    for name in sorted(out, key=lambda n: out[n].get(".text", 0)):
        d = out[name]
        f.write(f"{name} {d.get('.text', 0):08X} {d.get('.rodata', 0):08X}\n")
nm = subprocess.run(["mips-linux-gnu-nm", "-n", os.path.join(ROOT, "build", "slps_025.49.elf")],
                    capture_output=True, text=True, check=True).stdout
with open(os.path.join(ROOT, "ref", "syms.txt"), "w") as f:
    for line in nm.splitlines():
        p = line.split()
        if len(p) == 3 and p[1].isupper() and re.fullmatch(r"(?!D_8)[A-Za-z_]\w*", p[2]) and int(p[0], 16) >= 0x80000000:
            f.write(line + "\n")
