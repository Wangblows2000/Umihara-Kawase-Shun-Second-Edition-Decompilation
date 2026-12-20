#!/usr/bin/env python3
"""One-time split of asm/lib/text.s into PsyQ library objects (docs/LIBS.md
section 4 table) -> libs.txt, src/lib/<obj>.c with INCLUDE_ASM per function
(asm in asm/nonmatchings/lib/<obj>/), or asm/lib/obj/<obj>.s for objects
that are not padded to 16 bytes.

Each padded object's trailing nop padding is dropped from its asm: the build
assembles library objects without -no-pad-sections, so gas re-adds it (the
original objects are padded to 16 bytes the same way)."""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HDR = '.include "macro.inc"\n\n.set noat\n.set noreorder\n\n.section .text, "ax"\n\n'
VRAM = re.compile(r"^\s*/\* [0-9A-F]+ (8[0-9A-F]{7}) ([0-9A-F]{8}) \*/")


def rows():
    out = []
    for l in open(os.path.join(ROOT, "docs", "LIBS.md")):
        p = [x.strip() for x in l.split("|")]
        if len(p) > 3 and re.match(r"^8[0-9A-F]{7}-8[0-9A-F]{7}$", p[1]):
            s, e = (int(x, 16) for x in p[1].split("-"))
            lib = re.sub(r"\W", "", p[2]) or "unk"
            out.append((s, e, lib))
    return out


def blocks(lines):
    """[(name, first_vram, [lines])] from 'nonmatching NAME' to the next."""
    out, cur = [], None
    for ln in lines:
        m = re.match(r"^nonmatching (\w+)", ln)
        if m:
            cur = [m.group(1), None, []]
            out.append(cur)
        if cur is None:
            continue
        cur[2].append(ln)
        v = VRAM.match(ln)
        if v and cur[1] is None:
            cur[1] = int(v.group(1), 16)
    return out


def split_block(b, addr):
    """Split block b at vram addr into two blocks (new symbol func_<addr>)."""
    name, v0, ls = b
    new = f"func_{addr:08X}"
    i = next(k for k, ln in enumerate(ls) if (VRAM.match(ln) and int(VRAM.match(ln).group(1), 16) == addr))
    head = [ln for ln in ls[:i]]
    tail = ls[i:]
    end = [k for k, ln in enumerate(tail) if ln.startswith("endlabel")]
    tail = tail[:end[-1]] if end else tail
    head = [re.sub(r"^(nonmatching \w+), 0x[0-9A-F]+", r"\1", ln) for ln in head]
    head += [f"endlabel {name}\n"]
    tail = [f"nonmatching {new}\n", "\n", f"glabel {new}\n"] + tail + [f"endlabel {new}\n"]
    return [name, v0, head], [new, addr, tail]


def main():
    os.chdir(ROOT)
    if os.path.exists("libs.txt"):
        sys.exit("libs.txt exists; already split")
    lines = open("asm/lib/text.s").readlines()
    bl = blocks(lines)
    objs = rows()
    # make every object start a block start
    for s, e, lib in objs:
        if not any(b[1] == s for b in bl):
            k = max(i for i, b in enumerate(bl) if b[1] is not None and b[1] < s)
            a, b2 = split_block(bl[k], s)
            bl[k:k + 1] = [a, b2]
            print(f"split {a[0]} at {s:08X} -> {b2[0]}")
    order = []
    funcs_new = {}
    for s, e, lib in objs:
        name = f"{lib}_{s:08X}"
        mine = [b for b in bl if b[1] is not None and s <= b[1] < e]
        padded = (e - s) % 16 == 0 and s % 16 == 4
        if padded:
            # drop trailing nop padding that gas will re-add
            last = mine[-1][2]
            size = e - s
            idx = [k for k, ln in enumerate(last) if VRAM.match(ln)]
            n = 0
            while n < len(idx) and VRAM.match(last[idx[-1 - n]]).group(2) == "00000000" \
                    and re.search(r"\*/  nop", last[idx[-1 - n]]) \
                    and -(-(size - 4 * (n + 1)) // 16) * 16 == size:
                n += 1
            for k in sorted(idx[len(idx) - n:], reverse=True):
                del last[k]
            if n:
                last[:] = [re.sub(r"^(nonmatching \w+), 0x([0-9A-F]+)",
                                  lambda m: f"{m.group(1)}, 0x{int(m.group(2), 16) - 4 * n:X}", ln)
                           for ln in last]
            d = f"asm/nonmatchings/lib/{name}"
            os.makedirs(d, exist_ok=True)
            src = ['#include "lib.h"\n', "\n"]
            for b in mine:
                open(f"{d}/{b[0]}.s", "w").write(HDR + "".join(b[2]))
                src.append(f'INCLUDE_ASM("{d}", {b[0]});\n')
                src.append("\n")
            os.makedirs("src/lib", exist_ok=True)
            open(f"src/lib/{name}.c", "w").write("".join(src[:-1]))
            order.append(f"{name} c")
        else:
            os.makedirs("asm/lib/obj", exist_ok=True)
            open(f"asm/lib/obj/{name}.s", "w").write(HDR + "".join("".join(b[2]) for b in mine))
            order.append(f"{name} s")
        for b in mine:
            nxt = [x[1] for x in bl if x[1] is not None and x[1] > b[1]]
            funcs_new[b[0]] = (b[1], (min(nxt) if nxt else e) - b[1])
    open("libs.txt", "w").write("\n".join(order) + "\n")
    # fdiff links a library object at its real text address (no rodata yet)
    with open("ref/tu_layout.txt", "a") as f:
        for s, e, lib in objs:
            f.write(f"{lib}_{s:08X} {s:08X} 0\n")
    # keep funcs.txt sizes in step with any block split
    out = []
    seen = set()
    for l in open("funcs.txt"):
        n, v, sz = l.split()
        if n in funcs_new and funcs_new[n][1] != int(sz, 16):
            sz = f"{funcs_new[n][1]:X}"
        out.append(f"{n} {v} {sz}")
        seen.add(n)
        for nn, (vv, ss) in funcs_new.items():
            if nn not in seen and vv > int(v, 16) and nn.startswith("func_") and \
                    vv < int(v, 16) + int(l.split()[2], 16):
                out.append(f"{nn} {vv:08X} {ss:X}")
                seen.add(nn)
    open("funcs.txt", "w").write("\n".join(out) + "\n")
    print(f"{len(order)} objects")


if __name__ == "__main__":
    main()
