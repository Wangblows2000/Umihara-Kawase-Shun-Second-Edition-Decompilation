#!/usr/bin/env python3
"""Automated matching verification report.

For every game function: classify as
  matching       - implemented in C, fdiff byte-identical
  nonmatching    - C attempt exists under NON_MATCHING (asm still linked)
  unimplemented  - only INCLUDE_ASM
and, for C functions, re-verify with tools/fdiff.py.
Writes reports/matching_report.md and reports/functions.csv.
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)
funcs = {}
for line in open("funcs.txt"):
    n, v, s = line.split()
    funcs[n] = (int(v, 16), int(s, 16))

rows = []
for tu in [l.split()[0] for l in open("tus.txt") if l.strip()]:
    src = open(f"src/{tu}.c").read()
    asm_funcs = set(re.findall(r'INCLUDE_ASM\("[^"]+",\s*(\w+)\)', src))
    nonm = set()
    for blk in re.findall(r"#ifdef NON_MATCHING(.*?)#else", src, re.S):
        nonm |= set(re.findall(r"\b(func_[0-9A-F]{8})\s*\(", blk))
    for n in re.findall(r"^\w[\w\s\*]*?\b(func_[0-9A-F]{8})\s*\([^;]*$", src, re.M):
        pass
    names = sorted(set(re.findall(r"\bfunc_[0-9A-F]{8}\b", src)) & set(funcs),
                   key=lambda n: funcs[n][0])
    tu_lo = funcs[names[0]][0] if names else 0
    for n, (v, s) in sorted(funcs.items(), key=lambda x: x[1][0]):
        if not os.path.exists(f"asm/nonmatchings/{tu}/{n}.s") and n not in asm_funcs:
            # decompiled functions of this TU = those whose asm was removed
            pass
    owned = [n for n in funcs if os.path.exists(f"asm/nonmatchings/{tu}/{n}.s")]
    for n in sorted(set(asm_funcs) | set(owned), key=lambda x: funcs[x][0]):
        rows.append((n, tu, "nonmatching" if n in nonm else "unimplemented", ""))
    c_impl = [n for n in names if n not in asm_funcs and re.search(
        r"^[^\n;#]*\b" + n + r"\s*\([^;]*\)\s*\{", src, re.M)]
    for n in c_impl:
        r = subprocess.run([sys.executable, "tools/fdiff.py", n, f"src/{tu}.c", "-q"],
                           capture_output=True, text=True)
        ok = r.returncode == 0
        rows.append((n, tu, "matching" if ok else "FAILED", r.stdout.strip().splitlines()[-1] if r.stdout.strip() else r.stderr.strip()[:80]))

os.makedirs("reports", exist_ok=True)
rows.sort(key=lambda r: funcs[r[0]][0])
with open("reports/functions.csv", "w") as f:
    f.write("function,vram,size,tu,status\n")
    for n, tu, st, _ in rows:
        f.write(f"{n},{funcs[n][0]:08X},{funcs[n][1]:X},{tu},{st}\n")
cnt = {}
for r in rows:
    cnt[r[2]] = cnt.get(r[2], 0) + 1
bytes_m = sum(funcs[r[0]][1] for r in rows if r[2] == "matching")
total_b = sum(funcs[r[0]][1] for r in rows)
with open("reports/matching_report.md", "w") as f:
    f.write("# Matching report (game code)\n\n")
    for k in ("matching", "nonmatching", "unimplemented", "FAILED"):
        f.write(f"- {k}: {cnt.get(k, 0)}\n")
    f.write(f"- matching bytes: {bytes_m}/{total_b} ({100 * bytes_m / max(total_b, 1):.2f}%)\n\n")
    f.write("| function | tu | status | fdiff |\n|---|---|---|---|\n")
    for n, tu, st, d in rows:
        if st != "unimplemented":
            f.write(f"| {n} | {tu} | {st} | {d} |\n")
print({k: v for k, v in cnt.items()}, f"bytes {bytes_m}/{total_b}")
sys.exit(1 if cnt.get("FAILED") else 0)
