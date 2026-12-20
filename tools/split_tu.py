#!/usr/bin/env python3
"""Split a TU at a function: split_tu.py OLD_TU FIRST_FUNC_OF_NEW_TU
Everything from the definition / INCLUDE line of FIRST_FUNC (including
preceding INCLUDE_RODATA lines) moves to src/code_<addr>.c; the old file's
preamble (before the first function) is copied as the new file's preamble.
asm files of moved items are relocated and tus.txt is updated."""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
old, first = sys.argv[1], sys.argv[2]
new = "code_" + first[5:]
src = open(f"{ROOT}/src/{old}.c").read()
lines = src.split("\n")


def first_code_line():
    for i, l in enumerate(lines):
        if "INCLUDE_ASM" in l or "INCLUDE_RODATA" in l or re.match(r"^\w.*\bfunc_[0-9A-F]{8}\s*\(.*\)\s*\{?\s*$", l) or l.startswith("#ifdef NON_MATCHING"):
            if not l.rstrip().endswith(";") or "INCLUDE" in l:
                return i
    return len(lines)


pre_end = first_code_line()
# find the split point: the earliest line belonging to FIRST
idx = None
for i, l in enumerate(lines):
    if l.lstrip().startswith(("/*", "*", "//")):
        continue
    if re.search(r"\b" + first + r"\b", l) and not l.rstrip().endswith(";") or \
            re.search(r'INCLUDE_ASM\([^)]*\b' + first + r'\)', l):
        idx = i
        break
assert idx is not None, "function not found"
# pull back over preceding rodata includes / NON_MATCHING opener / comments
j = idx
while j > 0 and (lines[j - 1].strip() == "" or lines[j - 1].startswith("INCLUDE_RODATA")
                 or lines[j - 1].startswith("#ifdef NON_MATCHING") or lines[j - 1].startswith("/*")
                 or lines[j - 1].startswith(" *")):
    j -= 1
preamble = lines[:pre_end]
moved = lines[j:]
open(f"{ROOT}/src/{old}.c", "w").write("\n".join(lines[:j]).rstrip() + "\n")
body = "\n".join(moved).replace(f"asm/nonmatchings/{old}", f"asm/nonmatchings/{new}")
open(f"{ROOT}/src/{new}.c", "w").write("\n".join(preamble).rstrip() + "\n\n" + body.lstrip("\n"))
os.makedirs(f"{ROOT}/asm/nonmatchings/{new}", exist_ok=True)
for name in re.findall(r'INCLUDE_(?:ASM|RODATA)\("asm/nonmatchings/' + new + r'",\s*(\w+)\)', body):
    p = f"{ROOT}/asm/nonmatchings/{old}/{name}.s"
    if os.path.exists(p):
        os.rename(p, f"{ROOT}/asm/nonmatchings/{new}/{name}.s")
tus = [l.split() for l in open(f"{ROOT}/tus.txt") if l.strip()]
out = []
for t in tus:
    out.append(t)
    if t[0] == old:
        out.append([new, first[5:]])
open(f"{ROOT}/tus.txt", "w").write("\n".join(" ".join(t) for t in out) + "\n")
print(f"split {old} -> {new} at line {j}")
