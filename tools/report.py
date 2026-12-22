#!/usr/bin/env python3
"""Matching report of the game code: compares every function of the files in tus.txt with the
original (tools/fdiff.py: code, jump tables and constants at their final addresses).
Writes reports/matching_report.md and reports/functions.csv; exit status 1 if one differs."""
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


def check(job):
    n, tu = job
    r = subprocess.run([sys.executable, "tools/fdiff.py", n, f"src/{tu}.c", "-q"], capture_output=True, text=True)
    out = r.stdout.strip() or r.stderr.strip()
    return (n, tu, "matching" if r.returncode == 0 else "FAILED", out.splitlines()[-1][:80] if out else "")


jobs = []
for tu in [l.split()[0] for l in open("tus.txt") if l.strip()]:
    jobs += [(n, tu) for n in DEF.findall(open(f"src/{tu}.c").read()) if n in funcs]
with cf.ThreadPoolExecutor(os.cpu_count()) as ex:
    rows = list(ex.map(check, jobs))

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
    for k in ("matching", "FAILED"):
        f.write(f"- {k}: {cnt.get(k, 0)}\n")
    f.write(f"- matching bytes: {bytes_m}/{total_b} ({100 * bytes_m / max(total_b, 1):.2f}%)\n\n")
    f.write("| function | tu | status | fdiff |\n|---|---|---|---|\n")
    for n, tu, st, d in rows:
        f.write(f"| {n} | {tu} | {st} | {d} |\n")
print({k: v for k, v in cnt.items()}, f"bytes {bytes_m}/{total_b}")
sys.exit(1 if cnt.get("FAILED") else 0)
