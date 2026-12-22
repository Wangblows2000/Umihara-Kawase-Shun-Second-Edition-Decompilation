#!/usr/bin/env python3
"""fdiff every function defined in C (outside NON_MATCHING blocks) in the
given sources; with --nm also the C inside NON_MATCHING blocks (nmdiff).
Prints MATCH/DIFF counts and the names that do not match.
  checkc.py [--nm] [-j N] src/lib/*.c"""
import concurrent.futures as cf
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEF = re.compile(r"^[A-Za-z_][\w \t\*]*?\b(\w+)\s*\([^;{]*\)\s*(?:\n[^{;]*;)*\s*\{", re.M)
BLK = re.compile(r"#ifdef NON_MATCHING\n(.*?)#else\n(.*?)#endif\n", re.S)


def jobs(paths, nm):
    known = {l.split()[0] for l in open(os.path.join(ROOT, "funcs.txt"))}
    for p in paths:
        src = open(p).read()
        plain = BLK.sub("", src)
        for m in DEF.finditer(plain):
            if m.group(1) in known:
                yield ("fdiff", p, m.group(1))
        if nm:
            for b in BLK.finditer(src):
                for f in re.findall(r'INCLUDE_ASM\("[^"]+",\s*(\w+)\)', b.group(2)):
                    yield ("nmdiff", p, f)


def run(job):
    kind, p, f = job
    tool = os.path.join(ROOT, "tools", kind + ".py")
    args = [sys.executable, tool, f, p, "-q"] if kind == "fdiff" else [sys.executable, tool, p, f, "-q"]
    r = subprocess.run(args, capture_output=True, text=True, cwd=ROOT)
    return job, r.returncode == 0


def main():
    a = sys.argv[1:]
    nm = "--nm" in a
    j = 4
    if "-j" in a:
        j = int(a[a.index("-j") + 1])
    paths = [x for x in a if x.endswith(".c")]
    good_nm = []
    ok = {"fdiff": 0, "nmdiff": 0}
    bad = {"fdiff": [], "nmdiff": []}
    with cf.ThreadPoolExecutor(j) as ex:
        for (kind, p, f), good in ex.map(run, list(jobs(paths, nm))):
            if good:
                ok[kind] += 1
                if kind == "nmdiff":
                    good_nm.append(f)
            else:
                bad[kind].append(f)
    print(f"C functions: {ok['fdiff']} match, {len(bad['fdiff'])} differ: {' '.join(bad['fdiff'])}")
    if nm:
        print(f"NON_MATCHING blocks: {ok['nmdiff']} now match: "
              f"{len(bad['nmdiff'])} still differ")
        print("now matching: " + " ".join(good_nm))


if __name__ == "__main__":
    main()
