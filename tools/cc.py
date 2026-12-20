#!/usr/bin/env python3
"""Build driver for one C file: cpp | cc1 (gcc 2.8.1) | maspsx | gas.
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
