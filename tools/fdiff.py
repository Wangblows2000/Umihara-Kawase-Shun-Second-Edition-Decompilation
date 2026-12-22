#!/usr/bin/env python3
"""
Function-level matcher (asm-differ style).

  fdiff.py FUNC SRC.c [-q] [--cc1 PATH] [--flags "..."] [--rodata ADDR] [--keep]

SRC.c may be a copy outside src/ if it keeps the file name, and the name of its
directory where two files have the same name (libapi/pad.c, libetc/pad.c).
Compiles SRC.c through cpp | cc1 | maspsx | gas, links the object with
every known symbol placed at its original address and FUNC at its original
vram, then compares the bytes with the original executable and prints a
side-by-side disassembly of any differences.

Exit status 0 = byte-identical match.
"""
import argparse
import difflib
import os
import re
import subprocess
import sys
import tempfile

import rabbitizer

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import buildcfg  # noqa: E402

EXE = os.path.join(ROOT, "iso", "SLPS_025.49")
EXE_BASE = 0x80010100 - 0x800


def load_funcs():
    out = {}
    path = os.path.join(ROOT, "funcs.txt")
    for line in open(path):
        n, v, s = line.split()
        out[n] = (int(v, 16), int(s, 16))
    return out


def syms_script(path):
    """All known symbols as PROVIDE()s so the candidate links in place."""
    tables = ["ref/syms.txt", "funcs.txt", "undefined_syms_auto.txt", "undefined_funcs_auto.txt"]
    if os.path.exists(path) and os.path.getmtime(path) >= max(
            os.path.getmtime(os.path.join(ROOT, f)) for f in tables):
        return
    lines = []
    for f in ("undefined_syms_auto.txt", "undefined_funcs_auto.txt", "symbol_addrs.txt"):
        p = os.path.join(ROOT, f)
        if not os.path.exists(p):
            continue
        for line in open(p):
            m = re.match(r"\s*(\w+)\s*=\s*(0x[0-9A-Fa-f]+)", line)
            if m:
                # data/bss: see the ref/syms.txt part below
                hard = int(m.group(2), 16) >= 0x80067164 and f == "undefined_syms_auto.txt"
                lines.append(f"{m.group(1)} = {m.group(2)};" if hard else f"PROVIDE({m.group(1)} = {m.group(2)});")
    for n, (v, s) in load_funcs().items():
        lines.append(f"PROVIDE({n} = 0x{v:08X});")
    ref_elf = os.path.join(ROOT, "ref", "syms.txt")
    if os.path.exists(ref_elf):
        for line in open(ref_elf):
            p = line.split()
            if len(p) == 3 and re.match(r"^[A-Za-z_]\w*$", p[2]) and not p[2].startswith("."):
                if int(p[0], 16) >= 0x80067164:
                    # data/bss: C only ever has tentative (common) defs of
                    # these, so pin them to the original address
                    lines.append(f"{p[2]} = 0x{p[0]};")
                else:
                    lines.append(f"PROVIDE({p[2]} = 0x{p[0]});")
    tmp = f"{path}.{os.getpid()}"  # several fdiffs may run at once
    open(tmp, "w").write("\n".join(lines) + "\n")
    os.replace(tmp, path)


def dis(words, vram):
    res = []
    for i, w in enumerate(words):
        ins = rabbitizer.Instruction(w, vram=vram + i * 4)
        res.append(ins.disassemble(immOverride=None))
    return res


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("func")
    ap.add_argument("src")
    ap.add_argument("--cc1", default=None, help="default: profile of src (game/lib)")
    ap.add_argument("--flags", default=None)
    ap.add_argument("-q", action="store_true", help="only print score line")
    ap.add_argument("--keep", action="store_true")
    ap.add_argument("--rodata", type=lambda x: int(x, 16), default=0,
                    help="hex address for the candidate .rodata (scratch files)")
    a = ap.parse_args()

    funcs = load_funcs()
    if a.func not in funcs:
        sys.exit(f"unknown function {a.func}")
    vram, size = funcs[a.func]
    exe = open(EXE, "rb").read()
    off = vram - EXE_BASE
    target = [int.from_bytes(exe[off + i:off + i + 4], "little") for i in range(0, size, 4)]

    tmp = tempfile.mkdtemp(prefix="fdiff_")
    obj = os.path.join(tmp, "c.o")
    err = buildcfg.compile_c(a.src, obj, cc1=a.cc1, flags=a.flags, workdir=tmp)
    if err:
        print(err)
        sys.exit(2)
    script = os.path.join(ROOT, "ref", "fdiff_syms.ld")
    syms_script(script)
    ld = os.path.join(tmp, "link.ld")
    text_at, ro_at = vram, a.rodata if a.rodata else 0x90000000
    tu = buildcfg.tu_name(a.src)
    lay = os.path.join(ROOT, "ref", "tu_layout.txt")
    if os.path.exists(lay):
        for line in open(lay):
            p = line.split()
            if p[0] == tu:
                text_at = int(p[1], 16)
                if int(p[2], 16):
                    ro_at = int(p[2], 16)
    open(ld, "w").write(
        "_gp = 0x8007F228;\n"
        "SECTIONS {\n"
        f"  .text 0x{text_at:08X} : SUBALIGN(4) {{ *(.text) }}\n"
        f"  .rodata 0x{ro_at:08X} : SUBALIGN(4) {{ *(.rodata) }}\n"
        "  .data 0x90100000 : { *(.data) }\n"
        "  .sdata 0x8007F228 - 0x7FF0 + 0x10 : { *(.sdata) *(.scommon) }\n"
        "  .sbss : { *(.sbss) }\n"
        "  .bss 0x90200000 : { *(.bss) *(COMMON) }\n"
        "  /DISCARD/ : { *(.reginfo) *(.MIPS.abiflags) *(.pdr) *(.comment) *(.gnu.attributes) }\n"
        "}\n")
    elf = os.path.join(tmp, "c.elf")
    r = subprocess.run(["mips-linux-gnu-ld", "-EL", "--no-check-sections", "-nostdlib",
                        "-T", script, "-T", ld, "-o", elf, obj],
                       capture_output=True, text=True)
    if r.returncode:
        print(r.stderr)
        sys.exit(2)
    nm = subprocess.run(["mips-linux-gnu-nm", "-S", elf], capture_output=True, text=True).stdout
    cand_addr = None
    for line in nm.splitlines():
        p = line.split()
        if len(p) == 4 and p[3] == a.func:
            cand_addr = int(p[0], 16)
    if cand_addr is None:
        sys.exit(f"{a.func} not defined in {a.src}")
    binf = os.path.join(tmp, "c.bin")
    subprocess.check_call(["mips-linux-gnu-objcopy", "-O", "binary", "-j", ".text", elf, binf])
    text = open(binf, "rb").read()
    if cand_addr != vram:
        print(f"note: {a.func} linked at {cand_addr:08X}, original {vram:08X} "
              f"(earlier code in {a.src} changed size)")
    start = cand_addr - text_at
    vram_c = cand_addr
    # candidate size: up to next function symbol in .text or end
    addrs = sorted(int(l.split()[0], 16) for l in nm.splitlines()
                   if len(l.split()) >= 3 and l.split()[-2] in ("T", "t"))
    nxt = [x for x in addrs if x > cand_addr]
    end = (nxt[0] - text_at) if nxt else len(text)
    cand = [int.from_bytes(text[i:i + 4], "little") for i in range(start, min(end, len(text)) & ~3, 4)]
    # Strip trailing nop padding beyond the target size
    while len(cand) > len(target) and cand[-1] == 0:
        cand.pop()
    if buildcfg.profile(a.src)[0] == buildcfg.LIB_CC1:
        # library objects are padded to 16 bytes: the funcs.txt size of the
        # last function of an object includes the padding nops
        while target and target[-1] == 0 and len(target) > len(cand):
            target.pop()

    da, db = dis(target, vram), dis(cand, vram)
    n = max(len(da), len(db))
    bad = sum(1 for i in range(n) if i >= len(target) or i >= len(cand) or target[i] != cand[i])
    status = "MATCH" if bad == 0 and len(target) == len(cand) else "DIFF"
    print(f"{a.func}: {status} {bad} differing insns (target {len(target)} / candidate {len(cand)})")
    if status != "MATCH":
        # insertions shift the columns; an aligned count is the real distance
        norm = lambda xs: [re.sub(r"\. \+ 4 \+ \(.*?\)", "B", re.sub(r"\s+", " ", x)) for x in xs]
        sm = difflib.SequenceMatcher(None, norm(da), norm(db), autojunk=False)
        al = sum(max(i2 - i1, j2 - j1) for t, i1, i2, j1, j2 in sm.get_opcodes() if t != "equal")
        print(f"  aligned: {al} differing insns (branch offsets ignored)")
    if not a.q and status != "MATCH":
        for i in range(n):
            t = da[i] if i < len(da) else ""
            c = db[i] if i < len(db) else ""
            mark = " " if (i < len(target) and i < len(cand) and target[i] == cand[i]) else "*"
            print(f"{vram + i * 4:08X} {mark} {t:<40} | {c}")
    # TU rodata must also be byte-identical (jump tables, strings, consts)
    if ro_at != 0x90000000:
        rob = os.path.join(tmp, "ro.bin")
        subprocess.run(["mips-linux-gnu-objcopy", "-O", "binary", "-j", ".rodata", elf, rob])
        if os.path.exists(rob):
            ro = open(rob, "rb").read()
            o = ro_at - EXE_BASE
            ref = exe[o:o + len(ro)]
            nbad = sum(1 for x, y in zip(ro, ref) if x != y)
            if nbad:
                first = next(i for i in range(len(ro)) if ro[i] != ref[i])
                print(f"RODATA DIFF: {nbad} bytes differ in {a.src} .rodata "
                      f"(first at {ro_at + first:08X})")
                status = "DIFF"
    if not a.keep:
        subprocess.run(["rm", "-rf", tmp])
    sys.exit(0 if status == "MATCH" else 1)


if __name__ == "__main__":
    main()
