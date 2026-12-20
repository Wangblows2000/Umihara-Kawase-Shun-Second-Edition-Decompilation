#!/usr/bin/env python3
"""For each game TU, list symbols in the gp window accessed via %gp_rel vs
absolute %hi/%lo. Helps decide which variables a TU defines (gp) versus
declares extern (absolute) under ASPSX one-pass gp semantics."""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GP = 0x8007F228
lo, hi = GP - 0x8000, GP + 0x7FFF
base = os.path.join(ROOT, "asm", "nonmatchings")
only = sys.argv[1] if len(sys.argv) > 1 else None
for tu in sorted(os.listdir(base)):
    if only and tu != only:
        continue
    gp, ab = {}, {}
    for fn in sorted(os.listdir(os.path.join(base, tu))):
        if not fn.startswith("func_"):
            continue
        for l in open(os.path.join(base, tu, fn)):
            for m in re.finditer(r"%gp_rel\((\w+)\)", l):
                gp.setdefault(m.group(1), set()).add(fn[:-2])
            for m in re.finditer(r"%(?:hi|lo)\(((?:D|jtbl)_([0-9A-F]{8}))\)", l):
                a = int(m.group(2), 16)
                if lo <= a <= hi:
                    ab.setdefault(m.group(1), set()).add(fn[:-2])
    both = set(gp) & set(ab)
    print(f"{tu}: gp={len(gp)} abs_in_gp_window={len(ab)} both={len(both)}")
    if only:
        for s in sorted(set(gp) | set(ab)):
            print(f"   {s} {'GP ' if s in gp else '   '}{'ABS' if s in ab else ''}")
