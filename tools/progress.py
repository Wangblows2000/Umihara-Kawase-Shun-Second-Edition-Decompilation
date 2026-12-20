#!/usr/bin/env python3
"""Decompilation progress from the linked ELF: a function still built from
asm carries a `<name>.NON_MATCHING` marker symbol (see include/macro.inc).
Writes progress.csv and prints a summary."""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAME_END = 0x800502E0
elf = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "build", "slps_025.49.elf")
if not os.path.exists(elf):
    sys.exit(f"{elf} missing: run make first")
nm = subprocess.run(["mips-linux-gnu-nm", elf], capture_output=True, text=True, check=True).stdout
nonm = {l.split()[2][:-len(".NON_MATCHING")] for l in nm.splitlines()
        if l.split()[-1].endswith(".NON_MATCHING")}
rows = []
for line in open(os.path.join(ROOT, "funcs.txt")):
    n, v, s = line.split()
    v, s = int(v, 16), int(s, 16)
    if not n.startswith("func_"):
        continue
    rows.append((n, v, s, n not in nonm))


def stat(sel):
    done = [r for r in sel if r[3]]
    tb, db = sum(r[2] for r in sel), sum(r[2] for r in done)
    return len(done), len(sel), db, tb


with open(os.path.join(ROOT, "progress.csv"), "w") as f:
    f.write("function,vram,size,status\n")
    for n, v, s, d in rows:
        f.write(f"{n},{v:08X},{s:X},{'matching' if d else 'asm'}\n")
for label, sel in (("game", [r for r in rows if r[1] < GAME_END]),
                   ("libs", [r for r in rows if r[1] >= GAME_END]),
                   ("all ", rows)):
    d, t, db, tb = stat(sel)
    print(f"{label}: {d}/{t} functions ({100 * d / t:.2f}%), "
          f"{db}/{tb} bytes ({100 * db / tb:.2f}%)")
