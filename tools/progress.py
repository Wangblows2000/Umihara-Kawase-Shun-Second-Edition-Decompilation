#!/usr/bin/env python3
"""Progress measured on the built executable: a function counts as matching when it is compiled
from C and its bytes in build/SLPS_025.49 equal the original. Functions that were hand-written
assembly in the original (src/lib/**/*.s and BIOS_CALL stubs) are counted on their own, not as C.
Writes progress.csv and prints a summary."""
import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAME_END = 0x800502E0
LOAD = 0x80010100 - 0x800
paths = [os.path.join(ROOT, d, "SLPS_025.49") for d in ("build", "iso")]
if not os.path.exists(paths[0]):
    sys.exit("build/SLPS_025.49 missing: run make first")
built, orig = (open(p, "rb").read() for p in paths)
hand = set()
for f in glob.glob(os.path.join(ROOT, "src", "lib", "**", "*.s"), recursive=True):
    hand |= set(re.findall(r"^(?:glabel|dlabel) (\w+)", open(f).read(), re.M))
for f in glob.glob(os.path.join(ROOT, "src", "lib", "**", "*.c"), recursive=True):
    hand |= set(re.findall(r"^BIOS_CALL\((\w+)", open(f).read(), re.M))
rows = []
for line in open(os.path.join(ROOT, "funcs.txt")):
    n, v, s = line.split()
    v, s = int(v, 16), int(s, 16)
    a = slice(v - LOAD, v - LOAD + s)
    same = built[a] == orig[a]
    rows.append((n, v, s, "different" if not same else "handwritten" if n in hand else "matching"))


def stat(sel):
    done = [r for r in sel if r[3] == "matching"]
    tb, db = sum(r[2] for r in sel), sum(r[2] for r in done)
    return len(done), len(sel), db, tb


with open(os.path.join(ROOT, "progress.csv"), "w") as f:
    f.write("function,vram,size,status\n")
    for n, v, s, st in rows:
        f.write(f"{n},{v:08X},{s:X},{st}\n")
for label, sel in (("game", [r for r in rows if r[1] < GAME_END]),
                   ("libs", [r for r in rows if r[1] >= GAME_END and r[3] != "handwritten"]),
                   ("all C", [r for r in rows if r[3] != "handwritten"])):
    d, t, db, tb = stat(sel)
    print(f"{label}: {d}/{t} functions ({100 * d / t:.2f}%), "
          f"{db}/{tb} bytes ({100 * db / tb:.2f}%)")
h = [r for r in rows if r[3] == "handwritten"]
print(f"hand-written asm: {len(h)} functions, {sum(r[2] for r in h)} bytes; "
      f"different: {sum(r[3] == 'different' for r in rows)} functions")
