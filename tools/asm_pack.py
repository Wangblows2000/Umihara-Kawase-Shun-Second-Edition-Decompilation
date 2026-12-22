#!/usr/bin/env python3
"""Keep the repository free of disassembly.

  asm_pack.py pack     asm/ -> config/asm_templates.txt  (instruction/data lines
                       replaced by @@<vram> references; labels and directives kept)
  asm_pack.py unpack   splat output of your own SLPS_025.49 + templates -> asm/

`unpack` runs splat (build/splat/), copies ref/text_full.s, ref/rodata_full.s,
asm/header.s and asm/data/57864.data.s, then rebuilds every template file.
"""
import hashlib
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TPL = os.path.join(ROOT, "config", "asm_templates.txt")
SHA1 = "c963181767813564e494bc3423de3b65ef6194e1"
LINE = re.compile(r"^\s*/\* [0-9A-F]+ (8[0-9A-F]{7}) ")
WHOLE = {"asm/header.s", "asm/data/57864.data.s"}


def names():
    """{splat name: our name} from symbol_addrs.txt"""
    out = {}
    for ln in open(os.path.join(ROOT, "symbol_addrs.txt")):
        g = re.match(r"\s*(\w+)\s*=\s*0x([0-9A-Fa-f]{8});", ln)
        if g:
            for pre in ("func_", "D_", "jtbl_"):
                out[pre + g.group(2).upper()] = g.group(1)
    return out


def ref_maps():
    maps = {}
    for sec, path in (("t", "ref/text_full.s"), ("r", "ref/rodata_full.s")):
        m = {}
        for ln in open(os.path.join(ROOT, path)):
            g = LINE.match(ln)
            if g:
                m[g.group(1)] = ln.rstrip("\n")
        maps[sec] = m
    return maps


def asm_files():
    out = []
    for d, _, fs in os.walk(os.path.join(ROOT, "asm")):
        for f in fs:
            if f.endswith(".s"):
                rel = os.path.relpath(os.path.join(d, f), ROOT)
                if rel not in WHOLE:
                    out.append(rel)
    return sorted(out)


def pack():
    maps = ref_maps()
    out = []
    bad = 0
    for rel in asm_files():
        txt = open(os.path.join(ROOT, rel)).read().split("\n")
        sec = "r" if any(l.startswith(".section .rodata") for l in txt) else "t"
        out.append("=== " + rel)
        for ln in txt:
            g = LINE.match(ln)
            if g:
                v = g.group(1)
                if maps[sec].get(v) == ln:
                    out.append(f"@@{sec}{v}")
                    continue
                other = "t" if sec == "r" else "r"
                if maps[other].get(v) == ln:
                    out.append(f"@@{other}{v}")
                    continue
                bad += 1
                print(f"warn: {rel}: line differs from ref: {ln.strip()[:60]}", file=sys.stderr)
                ln = "@@!" + v + " " + ln[ln.index("*/") + 2:].strip().split()[0]
            out.append(ln)
    os.makedirs(os.path.dirname(TPL), exist_ok=True)
    open(TPL, "w").write("\n".join(out))
    print(f"packed {len(asm_files())} files, {bad} unmatched lines")
    return 1 if bad else 0


def run_splat():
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


def unpack(local=False):
    if not local:
        run_splat()
    maps = ref_maps()
    cur = None
    buf = []
    n = 0

    def flush():
        nonlocal n
        if cur:
            p = os.path.join(ROOT, cur)
            os.makedirs(os.path.dirname(p), exist_ok=True)
            open(p, "w").write("\n".join(buf[:-1] if buf and buf[-1] == "" else buf) + "\n")
            n += 1
    for ln in open(TPL).read().split("\n"):
        if ln.startswith("=== "):
            flush()
            cur, buf = ln[4:], []
        elif ln.startswith("@@!"):
            sys.exit(f"template {cur} has a line that is not in the reference: {ln}")
        elif ln.startswith("@@"):
            buf.append(maps[ln[2]][ln[3:]])
        else:
            buf.append(ln)
    flush()
    print(f"unpacked {n} asm files")


if __name__ == "__main__":
    os.chdir(ROOT)
    if sys.argv[1:] == ["pack"]:
        sys.exit(pack())
    if sys.argv[1:] == ["unpack"]:
        unpack()
    elif sys.argv[1:] == ["unpack-local"]:  # reuse existing ref/ and asm/header, data
        unpack(local=True)
    else:
        sys.exit(__doc__)
