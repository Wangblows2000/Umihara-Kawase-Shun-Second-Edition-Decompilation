#!/usr/bin/env python3
"""One-time split of asm/lib/text.s into PsyQ library objects (docs/LIBS.md
section 4 table) -> libs.txt, src/lib/<obj>.c with INCLUDE_ASM per function
(asm in asm/nonmatchings/lib/<obj>/), or asm/lib/obj/<obj>.s for objects
that are not padded to 16 bytes.

Each padded object's trailing nop padding is dropped from its asm: the build
assembles library objects without -no-pad-sections, so gas re-adds it (the
original objects are padded to 16 bytes the same way).

  libsplit.py          split asm/lib/text.s, then the rodata (below)
  libsplit.py rodata   split asm/lib/rodata.s only (after the text split)

Rodata split: every block of asm/lib/rodata.s goes to the object that uses
it (jump table: the object its .L targets are in; D_ symbol: the object whose
asm or C names it) as asm/nonmatchings/lib/<obj>/<sym>.s, included with
INCLUDE_RODATA from src/lib/<obj>.c in address order. A jump table is put
directly before the INCLUDE_ASM of its function (inside its NON_MATCHING
#else), so the table GCC emits for the C version lands at the same place.
Each object's .rodata is 16-byte padded relative to its start (all 19 owners;
buildcfg pads a library object's .rodata to 16 the same way), which fixes the
object boundaries inside blocks of unreferenced strings (e.g. the `$Id`
strings). ref/tu_layout.txt gets each object's rodata start."""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HDR = '.include "macro.inc"\n\n.set noat\n.set noreorder\n\n.section .text, "ax"\n\n'
RO_HDR = '.include "macro.inc"\n\n.section .rodata, "a"\n\n'
VRAM = re.compile(r"^\s*/\* [0-9A-F]+ (8[0-9A-F]{7}) ([0-9A-F]{8}) \*/")
RVRAM = re.compile(r"^\s*/\* [0-9A-F]+ (8[0-9A-F]{7})(?: [0-9A-F]{8})? \*/")
RO_END = 0x8001164C  # library rodata ends where the game .text starts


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


def ro_chunks(lines):
    """[[name, vram, lines]] for each `nonmatching` block of a rodata file
    (with the `.align 2` line in front of it)."""
    out = []
    for i, ln in enumerate(lines):
        m = re.match(r"^nonmatching (\w+)", ln)
        if m:
            if out and out[-1][2] and out[-1][2][-1].strip() == ".align 2":
                start = [out[-1][2].pop()]
            elif not out and i and lines[i - 1].strip() == ".align 2":
                start = [lines[i - 1]]
            else:
                start = []
            out.append([m.group(1), None, start])
        if out:
            out[-1][2].append(ln)
            v = RVRAM.match(ln)
            if v and out[-1][1] is None:
                out[-1][1] = int(v.group(1), 16)
    return out


def ro_split(c, addr):
    """Split chunk c at vram addr; the new chunk is D_<addr>."""
    name, v0, ls = c
    new = f"D_{addr:08X}"
    i = next(k for k, ln in enumerate(ls) if RVRAM.match(ln) and int(RVRAM.match(ln).group(1), 16) == addr)
    j = i
    if ls[j - 1].strip() == ".align 2" and ls[j - 2].strip() == ".align 2":
        j -= 1  # the item's own leading .align stays with it
    head = ls[:j] + [f"enddlabel {name}\n", "\n"]
    tail = ls[j:i] + [f"nonmatching {new}\n", "\n", f"dlabel {new}\n"] + \
        [f"enddlabel {new}\n" if ln.startswith("enddlabel") else ln for ln in ls[i:]]
    return [name, v0, head], [new, addr, tail]


def ro_items(c):
    return [int(RVRAM.match(ln).group(1), 16) for ln in c[2] if RVRAM.match(ln)]


def split_rodata():
    """asm/lib/rodata.s -> per-object rodata (see the module docstring)."""
    import glob
    objs = [l.split() for l in open("libs.txt") if l.strip()]
    order = [n for n, k in objs]
    starts = [int(n.rsplit("_", 1)[1], 16) for n in order]

    def obj_at(a):
        return max((s, n) for s, n in zip(starts, order) if s <= a)[1]
    lines = open("asm/lib/rodata.s").readlines()
    ch = ro_chunks(lines)
    # users of each symbol (asm and C of each object)
    users, jfunc = {}, {}
    for n, k in objs:
        files = glob.glob(f"asm/nonmatchings/lib/{n}/*.s") + glob.glob(f"src/lib/{n}.c") + \
            glob.glob(f"asm/lib/obj/{n}.s")
        for f in files:
            for s in set(re.findall(r"\b((?:D|jtbl)_8001[0-9A-F]{4})\b", open(f).read())):
                users.setdefault(s, set()).add(n)
                if s.startswith("jtbl_") and f.endswith(".s") and "nonmatchings" in f:
                    jfunc[s] = os.path.basename(f)[:-2]
    own = []
    for name, v, ls in ch:
        o = set(users.get(name, ()))
        o |= {obj_at(int(t, 16)) for t in re.findall(r"\.word \.L([0-9A-F]{8})", "".join(ls))}
        if len(o) > 1:
            sys.exit(f"{name}: used by several objects {sorted(o)}")
        own.append(o.pop() if o else None)
    # object boundaries inside unreferenced stretches: the first item start
    # that keeps the previous object's rodata a multiple of 16 bytes
    first = {}
    for k, (c, o) in enumerate(zip(ch, own)):
        if o and o not in first:
            first[o] = k
    seq = sorted(first, key=lambda o: first[o])
    if [o for o in order if o in first] != seq:
        sys.exit("rodata owners are not in link order")
    ostart = {}
    for a, b in zip(seq, seq[1:] + [None]):
        ostart.setdefault(a, ch[first[a]][1])
        if b is None:
            end = RO_END
        else:
            lo = max(k for k in range(first[b]) if own[k] == a)
            # a jump table is used whole; a D_ block only by its first item
            used = max([x for ln in ch[lo][2] if ".word .L" in ln
                        for x in [int(RVRAM.match(ln).group(1), 16)]] + [ch[lo][1]])
            cands = [x for c in ch[lo:first[b] + 1] for x in ro_items(c)
                     if x > used and x <= ch[first[b]][1] and (x - ostart[a]) % 16 == 0]
            if not cands:
                sys.exit(f"no 16-byte boundary between {a} and {b}")
            end = cands[0]
            ostart[b] = end
        if (end - ostart[a]) % 16:
            sys.exit(f"{a}: rodata size {end - ostart[a]:X} is not a multiple of 16")
    # split chunks at the boundaries, assign every chunk to an object
    k = 0
    while k < len(ch):
        cut = [s for s in ostart.values() if s in ro_items(ch[k]) and s != ch[k][1]]
        if cut:
            ch[k:k + 1] = list(ro_split(ch[k], cut[0]))
            print(f"split {ch[k][0]} at {cut[0]:08X}")
        k += 1
    bounds = sorted((s, o) for o, s in ostart.items())
    per = {}
    for name, v, ls in ch:
        o = max(b for b in bounds if b[0] <= v)[1]
        per.setdefault(o, []).append((name, ls))
        d = f"asm/nonmatchings/lib/{o}"
        os.makedirs(d, exist_ok=True)
        body = "".join(ls).rstrip("\n") + "\n"
        open(f"{d}/{name}.s", "w").write(RO_HDR + body)
    # INCLUDE_RODATA lines in the C sources
    for o, items in per.items():
        path = f"src/lib/{o}.c"
        src = open(path).read().split("\n")
        d = f"asm/nonmatchings/lib/{o}"

        def inc(n):
            return [f'INCLUDE_RODATA("{d}", {n});', ""]

        def block_of(fn):
            i = next(k for k, ln in enumerate(src) if re.match(r'INCLUDE_ASM\("[^"]+",\s*%s\)' % fn, ln))
            s = e = i
            for k in range(i - 1, -1, -1):
                if src[k].startswith("#endif") or src[k].startswith("#ifdef NON_MATCHING"):
                    if src[k].startswith("#ifdef NON_MATCHING") and any(
                            src[x].startswith("#else") for x in range(k, i)):
                        s = k
                        e = next(x for x in range(i, len(src)) if src[x].startswith("#endif"))
                    break
            while s > 0 and re.match(r"^\s*/\*.*\*/\s*$", src[s - 1]):
                s -= 1
            return s, i, e
        ins = {}  # line index -> lines to insert before it
        pend, last_e = [], None
        for n, ls in items:
            if n.startswith("jtbl_"):
                s, i, e = block_of(jfunc[n])
                ins.setdefault(s, []).extend(sum((inc(x) for x in pend), []))
                ins.setdefault(i, []).extend(inc(n))
                pend, last_e = [], e
            else:
                pend.append(n)
        if pend:
            if last_e is None:
                at = next((k for k, ln in enumerate(src)
                           if ln.startswith(("INCLUDE_ASM(", "#ifdef NON_MATCHING"))), len(src))
                while at > 0 and re.match(r"^\s*/\*.*\*/\s*$", src[at - 1]):
                    at -= 1
                ins.setdefault(at, []).extend(sum((inc(x) for x in pend), []))
            else:
                ins.setdefault(last_e + 1, []).extend([""] + sum((inc(x) for x in pend), [])[:-1])
        out = []
        for k, ln in enumerate(src + [None]):
            out.extend(ins.get(k, []))
            if ln is not None:
                out.append(ln)
        open(path, "w").write("\n".join(out))
    # rodata starts in ref/tu_layout.txt
    lay = []
    for l in open("ref/tu_layout.txt"):
        p = l.split()
        if len(p) >= 3 and p[0] in ostart:
            p[2] = f"{ostart[p[0]]:08X}"
            l = " ".join(p) + "\n"
        lay.append(l)
    open("ref/tu_layout.txt", "w").write("".join(lay))
    os.remove("asm/lib/rodata.s")
    print(f"rodata: {len(ch)} blocks in {len(per)} objects")


def main():
    os.chdir(ROOT)
    if sys.argv[1:] == ["rodata"]:
        if not os.path.exists("asm/lib/rodata.s"):
            sys.exit("asm/lib/rodata.s is already split")
        split_rodata()
        return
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
    split_rodata()


if __name__ == "__main__":
    main()
