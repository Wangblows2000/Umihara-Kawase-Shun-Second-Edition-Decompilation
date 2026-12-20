#!/usr/bin/env python3
"""
maspsx-lite: rewrite GCC 2.8.1 (-mgas) cc1 MIPS output so GNU as emits the
same machine code PsyQ ASPSX produced for SLPS-02549.

ASPSX behaviours reproduced (each verified against the original binary):
  * gp-relative addressing ONLY for symbols defined in the same file with
    size <= -G: `.comm`/`.lcomm`, or labels in .sdata/.sbss. `.extern`
    hints are ignored (small externs are addressed absolutely), which is
    why one global is %gp_rel in its own TU and %hi/%lo elsewhere.
  * `move a,b` -> `addu a,b,$0`
  * `.rdata` -> `.section .rodata` (keeps INCLUDE_RODATA ordering)
  * `div/divu/rem/remu` three-operand macros -> ASPSX trap-checked form
Usage: maspsx.py [-G N] file.s > out.s
"""
import re
import sys

label_id = [0]
MEM_OPS = {"lb", "lbu", "lh", "lhu", "lw", "lwl", "lwr", "sb", "sh", "sw",
           "swl", "swr", "lwc2", "swc2"}
SYM_ADDR = re.compile(r"^([A-Za-z_.$][\w.$]*)((?:[+-]\d+)?)$")


def new_label():
    label_id[0] += 1
    return f".Lmaspsx_{label_id[0]}"


def expand_div(op, rd, rs, rt, unsigned, want_hi):
    mf = "mfhi" if want_hi else "mflo"
    if not rt.startswith("$"):
        return [f"{op}\t{rd},{rs},{rt}"]
    l1 = new_label()
    out = [".set\tnoreorder", f"bnez\t{rt},{l1}",
           f"{'divu' if unsigned else 'div'}\t$0,{rs},{rt}", "break\t7", f"{l1}:"]
    if not unsigned:
        l2 = new_label()
        out += ["addiu\t$at,$0,-1", f"bne\t{rt},$at,{l2}", "lui\t$at,0x8000",
                f"bne\t{rs},$at,{l2}", "nop", "break\t6", f"{l2}:"]
    out += [f"{mf}\t{rd}", ".set\treorder"]
    return out


def collect_small(lines, gval):
    small = set()
    section = ".text"
    for raw in lines:
        s = raw.strip()
        m = re.match(r"^\.(comm|lcomm)\s+([\w.$]+)\s*,\s*(\d+)", s)
        if m and int(m.group(3)) <= gval:
            small.add(m.group(2))
            continue
        m = re.match(r"^\.section\s+([\w.]+)", s)
        if m:
            section = m.group(1)
            continue
        if s in (".text", ".data", ".rdata", ".sdata", ".sbss", ".bss"):
            section = s
            continue
        m = re.match(r"^([A-Za-z_.$][\w.$]*):", s)
        if m and section in (".sdata", ".sbss"):
            small.add(m.group(1))
    return small


def process(lines, gval=8):
    small = collect_small(lines, gval)
    out = []
    for raw in lines:
        line = raw.rstrip("\n")
        s = line.strip()
        if s.startswith("#"):
            continue
        if s == ".rdata":
            out.append("\t.section\t.rodata")
            continue
        if s.startswith(".extern"):
            continue
        m = re.match(r"^(\w+)\s+(.*?)\s*(#.*)?$", s)
        if m:
            op, args = m.group(1), [a.strip() for a in m.group(2).split(",")]
            if op == "move" and len(args) == 2:
                out.append(f"\taddu\t{args[0]},{args[1]},$0")
                continue
            if op in ("div", "divu", "rem", "remu") and len(args) == 3:
                out += [("\t" + x) if not x.endswith(":") else x
                        for x in expand_div(op, args[0], args[1], args[2],
                                            op.endswith("u"), op.startswith("rem"))]
                continue
            if op in MEM_OPS and len(args) == 2:
                sm = SYM_ADDR.match(args[1])
                if sm and sm.group(1) in small:
                    out.append(f"\t{op}\t{args[0]},%gp_rel({args[1]})($gp)")
                    continue
            if op == "la" and len(args) == 2:
                sm = SYM_ADDR.match(args[1])
                if sm and sm.group(1) in small:
                    out.append(f"\taddiu\t{args[0]},$gp,%gp_rel({args[1]})")
                    continue
        out.append(line)
    return out


def main():
    args = sys.argv[1:]
    gval = 8
    if args and args[0].startswith("-G"):
        g = args.pop(0)
        gval = int(g[2:]) if len(g) > 2 else int(args.pop(0))
    src = open(args[0]) if args else sys.stdin
    sys.stdout.write("\n".join(process(src.readlines(), gval)) + "\n")


if __name__ == "__main__":
    main()
