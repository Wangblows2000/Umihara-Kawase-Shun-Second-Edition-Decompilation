#!/usr/bin/env python3
"""Print the splat asm block for one function (for m2c / reading).
   getasm.py FUNC [asmfile] [--rodata]"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def get(func, path=None):
    paths = [path] if path else [os.path.join(ROOT, "ref", "text_full.s")]
    for p in paths:
        out, on = [], False
        for line in open(p):
            if re.match(rf"^(glabel|dlabel)\s+{func}\b", line):
                on = True
            if on:
                out.append(line)
                if re.match(rf"^(endlabel|enddlabel)\s+{func}\b", line):
                    return "".join(out)
    return None


if __name__ == "__main__":
    txt = get(sys.argv[1], sys.argv[2] if len(sys.argv) > 2 and not sys.argv[2].startswith("-") else None)
    if txt is None:
        sys.exit("not found")
    sys.stdout.write(".set noat\n.set noreorder\n.section .text\n" + txt)
