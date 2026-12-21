#!/usr/bin/env python3
"""gccdbg.py SRC.c FUNC [gls] [--cc1 PATH] [--keep DIR]

Compile FUNC's `#ifdef NON_MATCHING` candidate (like nmdiff.py) with an
instrumented GCC 2.8.1 cc1 and print, for FUNC only:
  g  global-alloc order: pseudo, refs, live length, calls crossed, priority,
     hard reg chosen (-1 = spilled; "(skip)" = not allocated here)
  l  local-alloc order per basic block: qty, pseudos, refs, birth/death,
     calls, suggested-reg counts, priority, hard reg
  s  every sched1/sched2 decision: picked insn UID and the sorted ready list
     as uid(p=INSN_PRIORITY c=class vs last scheduled insn l=LUID).
     Scheduling runs backwards from the block end; ties are broken by class,
     then by higher LUID (= later in the original RTL order).
Default "gls". Pseudo/insn numbers match the -dl/-dg/-dS/-dR dumps, which are
kept in build/gccdbg/FUNC/ (x.i.cse, .combine, .lreg, .greg, .sched, .sched2).

The instrumented cc1 is built by `sh tools/build_gcc.sh dbg` into
build/gcc/bdbg/cc1 (override with --cc1 or $GCCDBG_CC1). Its fprintf calls only
fire when $GCCDBG is set, so its code output is identical to the stock cc1.
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import buildcfg  # noqa: E402

args = [a for a in sys.argv[1:]]
cc1 = os.environ.get("GCCDBG_CC1") or os.path.join(ROOT, "build", "gcc", "bdbg", "cc1")
if "--cc1" in args:
    i = args.index("--cc1")
    cc1 = args[i + 1]
    del args[i:i + 2]
src_path, func = args[0], args[1]
what = args[2] if len(args) > 2 else "gls"

src = open(src_path).read()
BLK = re.compile(r"#ifdef NON_MATCHING\n(.*?)#else\n(.*?)#endif\n", re.S)
for m in BLK.finditer(src):
    if re.search(r'INCLUDE_ASM\("[^"]+",\s*%s\)' % func, m.group(2)):
        src = src[:m.start()] + m.group(1) + src[m.end():]
        break
d = os.path.join(ROOT, "build", "gccdbg", func)
os.makedirs(d, exist_ok=True)
tmp = os.path.join(d, os.path.basename(src_path))
open(tmp, "w").write(src)
pre = subprocess.run(["cpp", "-P", *buildcfg.CPP_FLAGS, tmp], capture_output=True, text=True, cwd=ROOT)
if pre.returncode:
    sys.exit(pre.stderr)
open(os.path.join(d, "x.i"), "w").write(pre.stdout)
env = dict(os.environ, GCCDBG=what, GCCDBG_FN=func)
r = subprocess.run([cc1, *buildcfg.CC1_FLAGS.split(), "-ds", "-dc", "-dl", "-dg", "-dS", "-dR", "x.i", "-o", "x.s"],
                   cwd=d, capture_output=True, text=True, env=env)
sys.stdout.write(r.stderr)
