#!/usr/bin/env python3
"""Build driver for one C file: cpp | cc1 | maspsx | gas. The compiler
and the flags (game or PsyQ library) come from buildcfg.py.
   cc.py SRC.c OUT.o"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import buildcfg  # noqa: E402

src, obj = sys.argv[1:3]
os.makedirs(os.path.dirname(obj), exist_ok=True)
work = obj[:-2] + ".d"
os.makedirs(work, exist_ok=True)
err = buildcfg.compile_c(src, os.path.abspath(obj), workdir=os.path.abspath(work))
if err:
    sys.stderr.write(err)
    sys.exit(1)
