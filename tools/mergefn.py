#!/usr/bin/env python3
"""mergefn.py REAL.c COPY.c FUNC

Parallel-safe merge of one function's `#ifdef NON_MATCHING` block from a
private working copy into the real TU.  Under a per-TU lock it:
  1. replaces FUNC's block in REAL with the block from COPY,
  2. if the C now matches (nmdiff MATCH) runs promote.py on REAL,
  3. runs checkc on REAL; if any plain C function differs, restores REAL.
Prints MERGED+PROMOTED, MERGED (draft only) or REJECTED and exits 0/0/1.
Top-of-file declarations are not merged: edit REAL first if the block
needs new ones."""
import fcntl
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BLK = re.compile(r"#ifdef NON_MATCHING\n(.*?)#else\n(.*?)#endif\n", re.S)


def find(src, func):
    for m in BLK.finditer(src):
        if re.search(r'INCLUDE_ASM\("[^"]+",\s*%s\)' % func, m.group(2)):
            return m
    return None


def run(*a):
    r = subprocess.run([sys.executable] + list(a), capture_output=True, text=True, cwd=ROOT)
    return r.returncode, r.stdout + r.stderr


def main():
    real, copy, func = sys.argv[1], sys.argv[2], sys.argv[3]
    real = os.path.abspath(real)
    lockdir = os.path.join(ROOT, "scratch", "locks")
    os.makedirs(lockdir, exist_ok=True)
    lock = open(os.path.join(lockdir, os.path.basename(real) + ".lock"), "w")
    fcntl.flock(lock, fcntl.LOCK_EX)
    new = find(open(copy).read(), func)
    if new is None:
        sys.exit("COPY has no NON_MATCHING block for " + func)
    src = open(real).read()
    old = find(src, func)
    if old is None:
        sys.exit("REAL has no NON_MATCHING block for %s (already promoted?)" % func)
    backup = src
    open(real, "w").write(src[:old.start()] + new.group(0) + src[old.end():])
    rc, out = run(os.path.join(ROOT, "tools", "nmdiff.py"), real, func, "-q")
    matched = rc == 0
    asm_before = None
    if matched:
        run(os.path.join(ROOT, "tools", "promote.py"), real)
    rc, out = run(os.path.join(ROOT, "tools", "checkc.py"), "-j", "1", real)
    if ", 0 differ" not in out:
        if matched:
            # promote.py deleted .s files; the caller must regenerate them.
            print("REJECTED after promote: checkc reports differences; REAL left as is for inspection")
            print(out[-800:])
            sys.exit(1)
        open(real, "w").write(backup)
        print("REJECTED: plain C functions differ with this block; REAL restored")
        print(out[-800:])
        sys.exit(1)
    still = find(open(real).read(), func) is not None
    print("MERGED+PROMOTED" if (matched and not still) else "MERGED (draft only, still NON_MATCHING)")


main()
