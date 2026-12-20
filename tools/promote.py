#!/usr/bin/env python3
"""Try every `#ifdef NON_MATCHING ... #else ... #endif` block in the given
TUs; if the C version matches (fdiff MATCH, no RODATA DIFF), make it the
real code and delete the asm it replaced.   promote.py src/code_X.c ..."""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BLK = re.compile(r"#ifdef NON_MATCHING\n(.*?)#else\n(.*?)#endif\n", re.S)


def try_file(path):
    tu = os.path.splitext(os.path.basename(path))[0]
    promoted = 0
    while True:
        src = open(path).read()
        changed = False
        for m in BLK.finditer(src):
            cbody, asm = m.group(1), m.group(2)
            funcs = re.findall(r'INCLUDE_ASM\("[^"]+",\s*(\w+)\)', asm)
            if not funcs:
                continue
            cand = src[:m.start()] + cbody + src[m.end():]
            tmpdir = os.path.join(ROOT, "scratch", "promote", "lib" if "/lib/" in os.path.abspath(path) else "")
            os.makedirs(tmpdir, exist_ok=True)
            tmp = os.path.join(tmpdir, tu + ".c")
            open(tmp, "w").write(cand)
            ok = True
            for f in funcs:
                r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "fdiff.py"), f, tmp, "-q"],
                                   capture_output=True, text=True, cwd=ROOT)
                if r.returncode != 0:
                    ok = False
                    break
            if ok:
                open(path, "w").write(cand)
                for name in re.findall(r'INCLUDE_(?:ASM|RODATA)\("asm/nonmatchings/[^"]+",\s*(\w+)\)', asm):
                    if not re.search(r'INCLUDE_(?:ASM|RODATA)\("[^"]+",\s*%s\)' % name, cand):
                        p = re.search(r'"(asm/nonmatchings/[^"]+)",\s*%s\)' % name, asm).group(1)
                        p = os.path.join(ROOT, p, name + ".s")
                        if os.path.exists(p):
                            os.remove(p)
                print(f"promoted {', '.join(funcs)} in {path}")
                promoted += 1
                changed = True
                break
        if not changed:
            return promoted


n = sum(try_file(p) for p in sys.argv[1:])
print(f"{n} blocks promoted")
