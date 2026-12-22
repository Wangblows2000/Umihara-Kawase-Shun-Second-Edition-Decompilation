#!/usr/bin/env python3
"""fdiff every function defined in C in the given sources. Prints the number
of functions that match and that differ, and the names of the latter.
  checkc.py [-j N] src/*/*.c src/lib/*/*.c
Static inline functions are not checked on their own."""
import concurrent.futures as cf
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEF = re.compile(r"^(?!static inline)[A-Za-z_][\w \t\*]*?\b(\w+)\s*\([^;{]*\)\s*(?:\n[^{;]*;)*\s*\{", re.M)


def jobs(paths):
    known = {l.split()[0] for l in open(os.path.join(ROOT, "funcs.txt"))}
    return [(p, f) for p in paths for f in DEF.findall(open(p).read()) if f in known]


def run(job):
    p, f = job
    r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "fdiff.py"), f, p, "-q"],
                       capture_output=True, text=True, cwd=ROOT)
    return f, r.returncode == 0


def main():
    a = sys.argv[1:]
    j = int(a[a.index("-j") + 1]) if "-j" in a else 4
    with cf.ThreadPoolExecutor(j) as ex:
        res = list(ex.map(run, jobs([x for x in a if x.endswith(".c")])))
    bad = [f for f, good in res if not good]
    print(f"C functions: {len(res) - len(bad)} match, {len(bad)} differ: {' '.join(bad)}")
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
