#!/usr/bin/env python3
"""
maspsx-lite: rewrite the MIPS output of cc1 (-mgas; GCC 2.8.1 for the game,
2.7.2.3 with -G0 for the PsyQ libraries) so that GNU as emits the same machine
code PsyQ ASPSX produced for SLPS-02549.

ASPSX behaviours reproduced (each verified against the original binary):
  * gp-relative addressing ONLY for symbols defined in the same file with
    size <= -G: `.comm`/`.lcomm`, or labels in .sdata/.sbss. `.extern`
    hints are ignored (small externs are addressed absolutely), which is
    why one global is %gp_rel in its own TU and %hi/%lo elsewhere.
  * `move a,b` -> `addu a,b,$0`
  * `.rdata` -> `.section .rodata` (constants stay in source order)
  * `div/divu/rem/remu` three-operand macros -> ASPSX trap-checked form
  * load-delay nops around labels, nops after an expanded division and the
    delay slots after a filled branch: see the functions below
Usage: maspsx.py [-G N] file.s > out.s
"""
import os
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
    # ASPSX order (verified against SLPS_025.49): div first, then the
    # zero check with a nop in its delay slot.
    out = [".set\tnoreorder", f"{'divu' if unsigned else 'div'}\t$0,{rs},{rt}",
           f"bnez\t{rt},{l1}", "nop", "break\t7", f"{l1}:"]
    if not unsigned:
        l2 = new_label()
        out += ["addiu\t$at,$0,-1", f"bne\t{rt},$at,{l2}", "lui\t$at,0x8000",
                f"bne\t{rs},$at,{l2}", "nop", "break\t6", f"{l2}:"]
    out += [f"{mf}\t{rd}\t#DIVMF", ".set\treorder"]
    return out


def div_mf_nops(lines):
    """ASPSX puts a nop after the mflo/mfhi of an expanded div/rem when the
    next instruction reads the result (all 13 such sites in SLPS_025.49;
    the 30 sites whose next instruction does not read it have no nop)."""
    # A label between the mflo and the reader gets the nop after it (as for
    # load delays, see label_load_nops).
    lines = list(lines)
    after = {}  # line index -> insert a nop after this line
    for i, line in enumerate(lines):
        if not line.endswith("#DIVMF"):
            continue
        lines[i] = line[:-len("#DIVMF")].rstrip()
        rd = lines[i].split()[-1]
        at = i
        for j in range(i + 1, len(lines)):
            t = lines[j].strip()
            if re.match(r"^[$\w.]+:$", t):
                at = j
                continue
            if not t or t.startswith("#") or t.startswith(".set"):
                continue
            op, args = parse_insn(t)
            if op is not None and reads_reg(op, args, rd):
                after[at] = True
            break
    out = []
    for i, line in enumerate(lines):
        out.append(line)
        if i in after:
            out.append("\tnop")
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


LOAD_OPS = {"lb", "lbu", "lh", "lhu", "lw", "lwl", "lwr"}
SRC_ALL_OPS = {"sb", "sh", "sw", "swl", "swr", "beq", "bne", "blez", "bgtz",
               "bltz", "bgez", "beqz", "bnez", "jr", "mthi", "mtlo", "mult",
               "multu", "div", "divu", "jalr", "j"}


def parse_insn(s):
    m = re.match(r"^([a-z][\w.]*)\s*(.*?)\s*(#.*)?$", s)
    if not m or s.endswith(":") or s.startswith("."):
        return None, []
    return m.group(1), [a.strip() for a in m.group(2).split(",")] if m.group(2) else []


def reads_reg(op, args, reg):
    srcs = args if op in SRC_ALL_OPS else args[1:]
    pat = re.compile(r"(^|[^\w$])" + re.escape(reg) + r"($|[^\w])")
    return any(pat.search(a) for a in srcs)


def label_load_nops(lines):
    """ASPSX fills a load delay that crosses a label with a nop placed AFTER
    the label; GNU as would put it before the label. Emit it explicitly."""
    out = []
    reorder = True
    last_load = None
    for i, line in enumerate(lines):
        s = line.strip()
        if s == ".set\tnoreorder" or s == ".set noreorder":
            reorder = False
        elif s == ".set\treorder" or s == ".set reorder":
            reorder = True
        if re.match(r"^[$\w.]+:$", s):
            out.append(line)
            if reorder and last_load:
                # next real instruction
                for nxt in lines[i + 1:]:
                    t = nxt.strip()
                    if not t or t.startswith("#") or t.startswith(".set"):
                        continue
                    op, args = parse_insn(t)
                    if op is None:
                        break
                    if reads_reg(op, args, last_load):
                        out.append("\tnop")
                    break
            last_load = None
            continue
        op, args = parse_insn(s)
        if op is not None:
            last_load = args[0] if op in LOAD_OPS and args else None
        out.append(line)
    return out


BRANCH_OPS = {"j", "jal", "jr", "jalr", "b", "bal", "beq", "bne", "beqz", "bnez",
              "blez", "bgtz", "bltz", "bgez", "bltzal", "bgezal"}


def writes_of(op, args):
    if op in ("jal", "jalr", "bltzal", "bgezal", "bal"):
        return {"$31"}
    if op in ("mult", "multu", "div", "divu", "mthi", "mtlo"):
        return {"hilo"}
    if op in SRC_ALL_OPS or not args:
        return set()
    return {args[0]}


def reads_of(op, args):
    regs = set()
    srcs = args if op in SRC_ALL_OPS else args[1:]
    for a in srcs:
        regs |= set(re.findall(r"\$\w+", a))
    if op in ("mfhi", "mflo"):
        regs.add("hilo")
    return regs


def single_insn(op, args):
    """True if the (reorder-mode) instruction is one machine instruction."""
    if op in ("la", "dla") or op in BRANCH_OPS:
        return False
    if op in LOAD_OPS | {"sb", "sh", "sw", "swl", "swr"}:
        return len(args) == 2 and "(" in args[1]
    if op == "li":
        try:
            v = int(args[1], 0)
        except (ValueError, IndexError):
            return False
        return -0x8000 <= v <= 0xFFFF
    return not op.startswith(".")


def fill_delay_slots(lines):
    """ASPSX-style delay slot filling for code compiled with
    -fno-delayed-branch (library profile): move the instruction before a
    branch into its delay slot when that is safe; GNU as (-O1) then only
    adds nops. Not done when it would put the branch right after a load
    whose result it reads (`lw $31; addu $sp; j $31` keeps the addu)."""
    out = []
    reorder = True
    for line in lines:
        s = line.strip()
        if s in (".set\tnoreorder", ".set noreorder"):
            reorder = False
        elif s in (".set\treorder", ".set reorder"):
            reorder = True
        op, args = parse_insn(s)
        if not reorder or op not in BRANCH_OPS:
            out.append(line)
            continue
        # previous instruction (no label/directive in between)
        k = len(out) - 1
        while k >= 0 and (not out[k].strip() or out[k].strip().startswith("#")):
            k -= 1
        if k < 0:
            out.append(line)
            continue
        p = out[k].strip()
        pop, pargs = parse_insn(p)
        if pop is None or not single_insn(pop, pargs):
            out.append(line)
            continue
        if writes_of(pop, pargs) & reads_of(op, args) or \
                reads_of(pop, pargs) & writes_of(op, args) or \
                writes_of(pop, pargs) & writes_of(op, args):
            out.append(line)
            continue
        # the instruction before p: a load the branch would then follow
        j = k - 1
        while j >= 0 and (not out[j].strip() or out[j].strip().startswith("#")):
            j -= 1
        if j >= 0:
            q = out[j].strip()
            if re.match(r"^[$\w.]+:$", q) or q.startswith(".set"):
                pass
            else:
                qop, qargs = parse_insn(q)
                if qop in LOAD_OPS and qargs and qargs[0] in reads_of(op, args):
                    out.append(line)
                    continue
        moved = out.pop(k)
        out += ["\t.set\tnoreorder", line, moved, "\t.set\treorder"]
    return out


def pin_after_noreorder(lines):
    """Library ASPSX never moves the first instruction after a `.set
    noreorder` block (GCC's own filled branch) into the delay slot of the
    reorder-mode branch that follows it; GNU as -O2 does. Emit that branch
    with an explicit nop. Checked on CdRead/CdReadBreak (libcd):
    `jal; addiu` block, `sw $0,36($16)`, `j` keeps `sw; j; nop`, while
    `li; sw; j` gets `li; j; sw`. All 4 lib sites of `br; slot; X; br2;
    nop` with X movable follow this rule (also _exeque after a beqz
    block); no other movable insn is left out of a slot in lib C code.
    maspsx's own div blocks do not count (ASPSX expanded those itself)."""
    out = []
    reorder = True
    block_div = False
    pinned = None  # the first insn after a GCC block, if it was the last insn
    seen_insn = True
    for line in lines:
        s = line.strip()
        if s in (".set\tnoreorder", ".set noreorder"):
            reorder = False
            block_div = False
            pinned = None
            out.append(line)
            continue
        if s in (".set\treorder", ".set reorder"):
            if not reorder:
                reorder = True
                seen_insn = block_div
            out.append(line)
            continue
        if not reorder:
            if s.endswith("#DIVMF"):
                block_div = True
            out.append(line)
            continue
        if not s or s.startswith("#") or s.startswith("."):
            out.append(line)
            continue
        if s.endswith(":"):
            pinned = None
            seen_insn = True
            out.append(line)
            continue
        op, args = parse_insn(s)
        if op is None:
            pinned = None
            seen_insn = True
            out.append(line)
            continue
        if op in BRANCH_OPS and pinned is not None:
            pop, pargs = parse_insn(pinned)
            if not (writes_of(pop, pargs) & reads_of(op, args) or
                    reads_of(pop, pargs) & writes_of(op, args) or
                    writes_of(pop, pargs) & writes_of(op, args)):
                out += ["\t.set\tnoreorder", line, "\tnop", "\t.set\treorder"]
                pinned = None
                seen_insn = True
                continue
        # GNU as never moves a load into a slot, nor the first half of a
        # macro (sym($reg) is lui/addu/op); those cases need nothing.
        if not seen_insn and single_insn(op, args) and op not in LOAD_OPS and \
                not (op in MEM_OPS and not re.match(r"^-?\d*\(\$\w+\)$", args[-1])):
            pinned = s
        else:
            pinned = None
        seen_insn = True
        out.append(line)
    return out


def process(lines, gval=8, fill=False):
    out = process_main(lines, gval)
    if fill:
        out = fill_delay_slots(out)
    elif gval == 0:
        out = pin_after_noreorder(out)
    if gval == 0 and not os.environ.get("MASPSX_LIBDIVNOP"):
        # Library ASPSX adds no nop after the div expansion's mflo/mfhi:
        # all 8 lib sites whose next insn reads the result have none
        # (e.g. _spu_FsetRXXa `mfhi $v0; beqz $v0`).
        out = [l[:-len("#DIVMF")].rstrip() if l.endswith("#DIVMF") else l for l in out]
    else:
        out = div_mf_nops(out)
    if gval == 0:
        # Library ASPSX (older) leaves the load-delay nop before the label,
        # where GNU as already puts it (8 sites in the libs, 0 against).
        return out
    return label_load_nops(out)


def process_main(lines, gval=8):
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
    fill = False
    if args and args[0] == "--fill":
        fill = True
        args.pop(0)
    if args and args[0].startswith("-G"):
        g = args.pop(0)
        gval = int(g[2:]) if len(g) > 2 else int(args.pop(0))
    src = open(args[0]) if args else sys.stdin
    sys.stdout.write("\n".join(process(src.readlines(), gval, fill)) + "\n")


if __name__ == "__main__":
    main()
