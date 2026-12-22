#!/usr/bin/env python3
"""Rename symbols everywhere: sources, headers, tables, docs and local asm.

  rename.py MAP [--dry]     MAP has one `old new` pair per line (# comments)

symbol_addrs.txt is the table of names. asm_pack.py applies it to the
disassembly, so names in asm/ always follow it. A rename is refused when the
new name is not a C identifier, is already in use, or occurs twice in MAP.
"""
import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KEYWORDS = set("""auto break case char const continue default do double else enum extern float for goto if int
long register return short signed sizeof static struct switch typedef union unsigned void volatile while asm inline
typeof""".split())
TABLES = ["funcs.txt", "tus.txt", "libs.txt", "undefined_syms_auto.txt", "undefined_funcs_auto.txt",
          "ref/syms.txt", "ref/text_full.s", "ref/rodata_full.s", "config/asm_templates.txt", "tools/mkld.py"]
WORD = re.compile(r"[A-Za-z_]\w*")
NOISE = re.compile(r'/\*.*?\*/|"(?:\\.|[^"\\\n])*"|//[^\n]*', re.S)


def targets():
    out = [p for p in TABLES if os.path.exists(p)]
    for pat in ("src/**/*.c", "src/**/*.h", "src/**/*.s", "include/*", "asm/**/*.s", "docs/*.md", "*.md"):
        out += glob.glob(pat, recursive=True)
    return sorted(set(p for p in out if os.path.isfile(p)))


def load_map(path):
    m = {}
    for n, line in enumerate(open(path), 1):
        p = line.split("#")[0].split()
        if not p:
            continue
        if len(p) != 2:
            sys.exit(f"{path}:{n}: expected `old new`")
        if p[0] in m:
            sys.exit(f"{path}:{n}: {p[0]} is listed twice")
        if p[0] != p[1]:
            m[p[0]] = p[1]
    return m


def addresses():
    out = {}
    for line in open("ref/syms.txt"):
        p = line.split()
        if len(p) == 3:
            out[p[2]] = int(p[0], 16)
    for line in open("funcs.txt"):
        p = line.split()
        out[p[0]] = int(p[1], 16)
    for f in ("undefined_syms_auto.txt", "undefined_funcs_auto.txt"):
        for line in open(f):
            g = re.match(r"\s*(\w+)\s*=\s*(0x[0-9A-Fa-f]+)", line)
            if g:
                out[g.group(1)] = int(g.group(2), 16)
    return out


def main(argv):
    os.chdir(ROOT)
    ren = load_map(argv[0])
    addr = addresses()
    files = targets()
    text = {p: open(p, encoding="utf-8", errors="surrogateescape").read() for p in files}
    code = [p for p in files if p.startswith(("src/", "include/"))]
    used = {}
    for p in code:
        for w in set(WORD.findall(NOISE.sub(" ", text[p]))):
            used.setdefault(w, p)
    bad = []
    seen = {}
    for old, new in ren.items():
        if old not in addr:
            bad.append(f"{old}: no such symbol")
        if not re.fullmatch(r"[A-Za-z_]\w*", new) or new in KEYWORDS:
            bad.append(f"{old} -> {new}: not a usable identifier")
        if new in seen:
            bad.append(f"{old} -> {new}: also the new name of {seen[new]}")
        seen[new] = old
        if new in addr and new not in ren:
            bad.append(f"{old} -> {new}: is a symbol already")
        elif new in used and new not in ren and "--force" not in argv:
            bad.append(f"{old} -> {new}: already used in {used[new]}")
    if bad:
        print("\n".join(bad))
        sys.exit(f"{len(bad)} problems, nothing changed")
    if "--dry" in argv:
        print(f"{len(ren)} renames are valid")
        return
    changed = 0
    for p in files:
        new = WORD.sub(lambda g: ren.get(g.group(0), g.group(0)), text[p])
        if new != text[p]:
            open(p, "w", encoding="utf-8", errors="surrogateescape").write(new)
            changed += 1
    # hand-written and unmatched functions keep one .s file each
    for p in glob.glob("asm/nonmatchings/**/*.s", recursive=True) + glob.glob("src/lib/asm/*.s"):
        base = os.path.splitext(os.path.basename(p))[0]
        if base in ren:
            os.rename(p, os.path.join(os.path.dirname(p), ren[base] + ".s"))
    table = {}
    for line in open("symbol_addrs.txt"):
        g = re.match(r"\s*(\w+)\s*=\s*0x([0-9A-Fa-f]+);", line)
        if g:
            table[int(g.group(2), 16)] = g.group(1)
    for old, new in ren.items():
        if not old.endswith("_abs"):  # alias of the same address
            table[addr[old]] = new
    with open("symbol_addrs.txt", "w") as f:
        f.write("// Names of functions and variables (tools/rename.py, tools/asm_pack.py)\n")
        for a in sorted(table):
            f.write(f"{table[a]} = 0x{a:08X};\n")
    print(f"{len(ren)} symbols renamed in {changed} files")


if __name__ == "__main__":
    main(sys.argv[1:])
