#!/usr/bin/env python3
"""Regenerate the parts of the build that come from your own executable.   extract.py

Runs splat on iso/SLPS_025.49 (into build/splat/), applies the names of symbol_addrs.txt and writes
  asm/header.s, asm/data/57864.data.s   PS-X EXE header and initialized data (linked by make)
  ref/text_full.s, ref/rodata_full.s    disassembly for reading (getasm.py); not used by make
None of these files is in the repository."""
import hashlib
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHA1 = "c963181767813564e494bc3423de3b65ef6194e1"


def names():
    """{splat name: our name} from symbol_addrs.txt"""
    out = {}
    for ln in open(os.path.join(ROOT, "symbol_addrs.txt")):
        g = re.match(r"\s*(\w+)\s*=\s*0x([0-9A-Fa-f]{8});", ln)
        if g:
            for pre in ("func_", "D_", "jtbl_"):
                out[pre + g.group(2).upper()] = g.group(1)
    return out


def extract():
    exe = os.path.join(ROOT, "iso", "SLPS_025.49")
    if not os.path.exists(exe):
        sys.exit("put your SLPS_025.49 in iso/ (see README)")
    if hashlib.sha1(open(exe, "rb").read()).hexdigest() != SHA1:
        sys.exit("iso/SLPS_025.49 sha1 mismatch")
    tmp = os.path.join(ROOT, "build", "splat")
    shutil.rmtree(tmp, ignore_errors=True)
    os.makedirs(tmp)
    cfg = open(os.path.join(ROOT, "splat", "slps_025.49.yaml")).read()
    cfg = cfg.replace("base_path: .", f"base_path: {ROOT}")
    cfg = cfg.replace("asm_path: asm", "asm_path: build/splat/asm")
    cfg = cfg.replace("  platform: psx", "  platform: psx\n  generate_asm_macros_files: False")
    cfg = cfg.replace("ld_script_path: slps_025.49.ld", "ld_script_path: build/splat/splat.ld")
    # splat must not read symbol_addrs.txt: names() applies it afterwards
    open(os.path.join(tmp, "no_symbols.txt"), "w").close()
    cfg = cfg.replace("  basename:", "  symbol_addrs_path: build/splat/no_symbols.txt\n  basename:")
    cfg = re.sub(r"(undefined_\w+_auto_path): ", r"\1: build/splat/", cfg)
    cfgp = os.path.join(tmp, "cfg.yaml")
    open(cfgp, "w").write(cfg)
    subprocess.check_call([sys.executable, "-m", "splat", "split", cfgp],
                          stdout=subprocess.DEVNULL, cwd=ROOT)
    sa = os.path.join(tmp, "asm")
    os.makedirs(os.path.join(ROOT, "ref"), exist_ok=True)
    os.makedirs(os.path.join(ROOT, "asm", "data"), exist_ok=True)
    ren = names()
    for src, dst in (("1D4C.s", "ref/text_full.s"), ("data/800.rodata.s", "ref/rodata_full.s"),
                     ("header.s", "asm/header.s"), ("data/57864.data.s", "asm/data/57864.data.s")):
        txt = open(os.path.join(sa, src)).read()
        txt = re.sub(r"\b(?:func|D|jtbl)_[0-9A-F]{8}\b", lambda g: ren.get(g.group(0), g.group(0)), txt)
        open(os.path.join(ROOT, dst), "w").write(txt)


if __name__ == "__main__":
    extract()
    print("wrote asm/ and ref/*_full.s")
