#!/usr/bin/env python3
"""nmdiff.py SRC.c FUNC: fdiff the C inside FUNC's `#ifdef NON_MATCHING`
block (every other block keeps its asm branch)."""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
src_path, func = sys.argv[1], sys.argv[2]
src = open(src_path).read()
BLK = re.compile(r"#ifdef NON_MATCHING\n(.*?)#else\n(.*?)#endif\n", re.S)
for m in BLK.finditer(src):
    if re.search(r'INCLUDE_ASM\("[^"]+",\s*%s\)' % func, m.group(2)):
        cand = src[:m.start()] + m.group(1) + src[m.end():]
        break
else:
    sys.exit("no NON_MATCHING block for " + func)
d = os.path.join(ROOT, "build", "nmdiff", func, "lib" if "/lib/" in os.path.abspath(src_path) else "")
os.makedirs(d, exist_ok=True)
tmp = os.path.join(d, os.path.basename(src_path))
open(tmp, "w").write(cand)
sys.exit(subprocess.call([sys.executable, os.path.join(ROOT, "tools", "fdiff.py"), func, tmp] + sys.argv[3:], cwd=ROOT))
