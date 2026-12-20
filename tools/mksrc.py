#!/usr/bin/env python3
"""
Generate the source tree from the splat disassembly (one-time; re-run only
with --force on a clean tree).

  * game text (0x8001164C..0x800502E0) -> asm/nonmatchings/<tu>/<func>.s
  * game rodata (0x80010100..0x80010AAC) -> asm/nonmatchings/<tu>/<item>.s,
    each item attached to a function so that rodata emission order stays
    monotonic in address (INCLUDE_RODATA placed right before INCLUDE_ASM)
  * src/<tu>.c with INCLUDE_RODATA / INCLUDE_ASM lines
  * library text/rodata stay as plain asm: asm/lib/text.s, asm/lib/rodata.s
  * tus.txt: TU name + first function, consumed by tools/mkld.py
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TEXT = os.path.join(ROOT, "ref", "text_full.s")
RODATA = os.path.join(ROOT, "ref", "rodata_full.s")
GAME_TEXT_END = 0x800502E0
GAME_RODATA_END = 0x80010AAC
FUNCS_PER_TU = 24

HDR_TEXT = '.include "macro.inc"\n\n.set noat\n.set noreorder\n\n.section .text, "ax"\n\n'
HDR_RO = '.include "macro.inc"\n\n.section .rodata, "a"\n\n'


def blocks(path, start_re, end_re):
    """Split a splat file into (preamble, [(name, text)], tail)."""
    lines = open(path).read().split("\n")
    out, i, pre = [], 0, []
    cur = None
    pending_align = []
    while i < len(lines):
        l = lines[i]
        m = re.match(start_re, l)
        if cur is None and m:
            cur = [m.group(1), pending_align + [l]]
            pending_align = []
        elif cur is not None:
            cur[1].append(l)
            if re.match(end_re.format(re.escape(cur[0])), l):
                out.append((cur[0], "\n".join(cur[1]) + "\n"))
                cur = None
        else:
            if l.startswith(".align"):
                pending_align.append(l)
            elif l.strip():
                pre.append(l)
                pending_align = []
        i += 1
    return pre, out


def vram_of(text):
    m = re.search(r"/\*\s+[0-9A-F]+\s+([0-9A-F]{8})\b", text)
    return int(m.group(1), 16) if m else None


def main():
    if os.path.exists(os.path.join(ROOT, "src")) and "--force" not in sys.argv:
        sys.exit("src/ exists; refusing (use --force)")
    _, fblocks = blocks(TEXT, r"^nonmatching (\w+)", r"^(?:endlabel|enddlabel) {}\s*$")
    _, rblocks = blocks(RODATA, r"^nonmatching (\w+)", r"^enddlabel {}\s*$")

    funcs = [(n, vram_of(t), t) for n, t in fblocks]
    game = [f for f in funcs if f[1] < GAME_TEXT_END]
    lib = [f for f in funcs if f[1] >= GAME_TEXT_END]
    ro = [(n, vram_of(t), t) for n, t in rblocks]
    game_ro = [r for r in ro if r[1] < GAME_RODATA_END]
    lib_ro = [r for r in ro if r[1] >= GAME_RODATA_END]
    assert sum(len(t) for _, _, t in funcs) > 0

    fidx = {n: i for i, (n, _, _) in enumerate(game)}
    # desired owner = first game function referencing the item
    desired = []
    for n, v, t in game_ro:
        best = None
        for i, (fn, fv, ft) in enumerate(game):
            if re.search(r"\b" + re.escape(n) + r"\b", ft):
                best = i
                break
        desired.append(best)
    # suffix min of desired, then monotonic clamp
    suffix = [None] * len(desired)
    m = None
    for i in range(len(desired) - 1, -1, -1):
        if desired[i] is not None:
            m = desired[i] if m is None else min(m, desired[i])
        suffix[i] = m
    owner, prev = [], 0
    for i in range(len(desired)):
        g = suffix[i] if suffix[i] is not None else prev
        g = max(g, prev)
        owner.append(g)
        prev = g
    ro_of = {}
    for (n, v, t), g in zip(game_ro, owner):
        ro_of.setdefault(g, []).append((n, v, t))

    # TU partition: chunks of FUNCS_PER_TU, boundary moved forward until the
    # first rodata item of the new TU is 8-aligned (or it has no rodata).
    tus, cur = [], []
    for i, f in enumerate(game):
        if len(cur) >= FUNCS_PER_TU:
            items = ro_of.get(i, [])
            if not items or items[0][1] % 8 == 0:
                tus.append(cur)
                cur = []
        cur.append(i)
    if cur:
        tus.append(cur)

    os.makedirs(os.path.join(ROOT, "src"), exist_ok=True)
    tulist = []
    for tu in tus:
        name = f"code_{game[tu[0]][1]:08X}"
        tulist.append((name, game[tu[0]][1]))
        d = os.path.join(ROOT, "asm", "nonmatchings", name)
        os.makedirs(d, exist_ok=True)
        c = ['#include "common.h"', ""]
        for i in tu:
            fn, fv, ft = game[i]
            for rn, rv, rt in ro_of.get(i, []):
                open(os.path.join(d, rn + ".s"), "w").write(HDR_RO + rt)
                c.append(f'INCLUDE_RODATA("asm/nonmatchings/{name}", {rn});')
                c.append("")
            open(os.path.join(d, fn + ".s"), "w").write(HDR_TEXT + ft)
            c.append(f'INCLUDE_ASM("asm/nonmatchings/{name}", {fn});')
            c.append("")
        open(os.path.join(ROOT, "src", name + ".c"), "w").write("\n".join(c))

    os.makedirs(os.path.join(ROOT, "asm", "lib"), exist_ok=True)
    # library parts are copied verbatim (they contain inter-object padding)
    def tail_from(path, first):
        txt = open(path).read()
        i = txt.index(f"nonmatching {first}")
        j = txt.rfind("\n", 0, i - 1)
        k = txt.rfind("\n", 0, j)
        if txt[k + 1:j].startswith(".align"):
            j = k
        return txt[j + 1:]
    open(os.path.join(ROOT, "asm", "lib", "text.s"), "w").write(
        HDR_TEXT + tail_from(TEXT, lib[0][0]))
    open(os.path.join(ROOT, "asm", "lib", "rodata.s"), "w").write(
        HDR_RO + tail_from(RODATA, lib_ro[0][0]))
    with open(os.path.join(ROOT, "tus.txt"), "w") as f:
        for n, v in tulist:
            f.write(f"{n} {v:08X}\n")
    print(f"{len(game)} game funcs in {len(tus)} TUs, {len(game_ro)} game rodata items, "
          f"{len(lib)} lib funcs, {len(lib_ro)} lib rodata items")


if __name__ == "__main__":
    main()
