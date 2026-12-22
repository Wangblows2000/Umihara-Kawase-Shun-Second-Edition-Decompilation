#!/usr/bin/env python3
"""Automated matching verification report.

For every game function: classify as
  matching       - implemented in C, fdiff byte-identical
  nonmatching    - C attempt exists under NON_MATCHING (asm still linked)
  unimplemented  - only INCLUDE_ASM
and, for C functions, re-verify with tools/fdiff.py.
Writes reports/matching_report.md and reports/functions.csv.
"""
import concurrent.futures as cf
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

DEF = re.compile(r"^[A-Za-z_][\w \t\*]*?\b(\w+)\s*\([^;{]*\)\s*(?:\n[^{;]*;)*\s*\{", re.M)
BLK = re.compile(r"#ifdef NON_MATCHING\n(.*?)#else\n(.*?)#endif\n", re.S)


def check(job):
    n, tu = job
    r = subprocess.run([sys.executable, "tools/fdiff.py", n, f"src/{tu}.c", "-q"], capture_output=True, text=True)
    out = r.stdout.strip() or r.stderr.strip()
    return (n, tu, "matching" if r.returncode == 0 else "FAILED", out.splitlines()[-1][:80] if out else "")


rows, jobs = [], []
for tu in [l.split()[0] for l in open("tus.txt") if l.strip()]:
    src = open(f"src/{tu}.c").read()
    plain = BLK.sub(lambda m: m.group(2), src)
    drafts = {n for m in BLK.finditer(src) for n in DEF.findall(m.group(1))}
    for n in re.findall(r'INCLUDE_ASM\("[^"]+",\s*(\w+)\)', plain):
        rows.append((n, tu, "nonmatching" if n in drafts else "unimplemented", ""))
    jobs += [(n, tu) for n in DEF.findall(plain) if n in funcs]
with cf.ThreadPoolExecutor(os.cpu_count()) as ex:
    rows += ex.map(check, jobs)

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
