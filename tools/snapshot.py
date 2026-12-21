#!/usr/bin/env python3
"""Integrate the working tree into a verified snapshot.

Builds a clean copy (build/snapshot) from HEAD + the working tree's src/,
asm/nonmatchings/<tu>/ and shared tables. While the build does not match
the original, the translation unit that causes the first difference is put
back to its HEAD version. Prints the TUs it kept and the ones it reverted.

  snapshot.py            build and report
  snapshot.py --stage    also stage the files of the verified snapshot
                         (packed asm templates, progress.csv, README dashboard)
                         into the working repository's index; then commit.
"""
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SNAP = os.path.join(ROOT, "build", "snapshot")
SHARED = ["funcs.txt", "tus.txt", "ref/tu_layout.txt", "slps_025.49.ld",
          "include", "Makefile", "tools", "undefined_syms_auto.txt",
          "undefined_funcs_auto.txt", "symbol_addrs.txt", "docs",
          "libs.txt", "src/lib", "asm/nonmatchings/lib", "asm/lib/obj"]


def sh(cmd, cwd, check=True):
    r = subprocess.run(cmd, cwd=cwd, shell=True, capture_output=True, text=True)
    if check and r.returncode:
        sys.exit(f"{cmd} failed:\n{r.stdout[-2000:]}{r.stderr[-2000:]}")
    return r


def copy(src, dst):
    if os.path.isdir(src):
        shutil.rmtree(dst, ignore_errors=True)
        shutil.copytree(src, dst, symlinks=True)
    elif os.path.exists(src):
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copy(src, dst)


LIBNAMES = set()


def tus_of(root):
    return [l.split()[0] for l in open(os.path.join(root, "ref", "tu_layout.txt")) if l.strip()]


def rel_src(t):
    return f"src/lib/{t}.c" if t in LIBNAMES else f"src/{t}.c"


def rel_asm(t):
    return f"asm/nonmatchings/lib/{t}" if t in LIBNAMES else f"asm/nonmatchings/{t}"


def layout(root):
    out = []
    for l in open(os.path.join(root, "ref", "tu_layout.txt")):
        p = l.split()
        if len(p) >= 3:
            out.append((int(p[1], 16), int(p[2], 16), p[0]))
    return out


def tu_at(root, addr, idx):
    best = None
    for t in sorted(layout(root), key=lambda x: x[idx]):
        if t[idx] <= addr:
            best = t[2]
    return best


def first_bad(snap):
    """TU responsible for the first difference, or None if the build matches."""
    r = sh("make 2>&1", snap, check=False)
    if r.returncode == 0 and "OK:" in r.stdout:
        return None, r.stdout
    elf = os.path.join(snap, "build", "slps_025.49.elf")
    if not os.path.exists(elf):
        m = re.search(r"\*\*\* \[\S+: build/src/(code_\w+)\.o\]", r.stdout) or \
            re.search(r"build/src/(code_\w+)\.o", r.stdout.split("cc1 failed")[0].splitlines()[-1] if "cc1 failed" in r.stdout else "")
        return (m.group(1) if m else "?"), r.stdout[-1500:]
    ref = {}
    for l in open(os.path.join(snap, "ref", "syms.txt")):
        p = l.split()
        if len(p) == 3:
            ref[p[2]] = int(p[0], 16)
    nm = sh(f"mips-linux-gnu-nm -n {elf}", snap).stdout.split("\n")
    prev = None
    for l in nm:
        p = l.split()
        if len(p) != 3 or p[2] not in ref or p[2].startswith(("__gnu", "gcc2")) or p[2].endswith("NON_MATCHING"):
            continue
        a = int(p[0], 16)
        if a != ref[p[2]]:
            v = prev if prev is not None else a
            if v < 0x8001164C:
                return tu_at(snap, v, 1), f"rodata shift at {p[2]}"
            return tu_at(snap, v, 0), f"text shift at {p[2]}"
        prev = a
    a = open(os.path.join(snap, "build", "SLPS_025.49"), "rb").read()
    b = open(os.path.join(snap, "iso", "SLPS_025.49"), "rb").read()
    for line in open(os.path.join(snap, "funcs.txt")):
        name, v, s = line.split()
        v, s = int(v, 16), int(s, 16)
        o = v - 0x80010100 + 0x800
        if a[o:o + s] != b[o:o + s]:
            return tu_at(snap, v, 0), f"bytes differ in {name}"
    for i in range(min(len(a), len(b))):
        if a[i] != b[i]:
            v = i - 0x800 + 0x80010100
            return tu_at(snap, v, 1 if v < 0x8001164C else 0), f"diff at {v:08X}"
    return "?", "size differs"


def main():
    os.chdir(ROOT)
    shutil.rmtree(SNAP, ignore_errors=True)
    sh(f"git clone -q {ROOT} {SNAP}", ROOT)
    os.makedirs(os.path.join(SNAP, "iso"), exist_ok=True)
    shutil.copy("iso/SLPS_025.49", os.path.join(SNAP, "iso", "SLPS_025.49"))
    for v in ("2.8.1", "2.7.2"):
        if os.path.exists(f"tools/gcc-{v}"):
            os.symlink(os.path.realpath(f"tools/gcc-{v}"), os.path.join(SNAP, "tools", f"gcc-{v}"))
    shutil.copytree("ref", os.path.join(SNAP, "ref"), dirs_exist_ok=True)
    os.makedirs(os.path.join(SNAP, "asm"), exist_ok=True)
    for f in ("asm/header.s", "asm/data", "asm/lib"):
        copy(f, os.path.join(SNAP, f))
    copy("tools/asm_pack.py", os.path.join(SNAP, "tools", "asm_pack.py"))
    sh("python3 tools/asm_pack.py unpack-local", SNAP)
    head_asm = os.path.join(SNAP, "asm", "nonmatchings")
    shutil.copytree(head_asm, os.path.join(SNAP, "build", "head_nonmatchings"))
    # overlay the working tree
    for f in SHARED:
        if f == "tools":
            for t in os.listdir("tools"):
                if t.endswith((".py", ".sh")):
                    copy(os.path.join("tools", t), os.path.join(SNAP, "tools", t))
            continue
        copy(f, os.path.join(SNAP, f))
    if os.path.exists("libs.txt") and not os.path.exists("asm/lib/text.s"):
        p = os.path.join(SNAP, "asm", "lib", "text.s")
        if os.path.exists(p):
            os.remove(p)  # libraries are split into objects (tools/libsplit.py)
    if os.path.exists("libs.txt") and not os.path.exists("asm/lib/rodata.s"):
        p = os.path.join(SNAP, "asm", "lib", "rodata.s")
        if os.path.exists(p):
            os.remove(p)  # library rodata is split per object (libsplit.py rodata)
    kept, reverted = [], []
    tus = tus_of(ROOT)
    if os.path.exists("libs.txt"):
        LIBNAMES.update(l.split()[0] for l in open("libs.txt") if l.strip() and l.split()[1] == "c")
    for tu in tus:
        copy(rel_src(tu), os.path.join(SNAP, rel_src(tu)))
        copy(rel_asm(tu), os.path.join(SNAP, rel_asm(tu)))
    head_tus = set(subprocess.run(["git", "show", "HEAD:tus.txt"], cwd=ROOT,
                                  capture_output=True, text=True).stdout.split())
    new_tus = [t for t in tus if t not in head_tus and t not in LIBNAMES]
    layout_reverted = False

    def revert_layout():
        """Drop TU splits made since HEAD: shared tables and split parents
        go back to HEAD, new TUs are removed."""
        for f in ("funcs.txt", "tus.txt", "ref/tu_layout.txt", "slps_025.49.ld"):
            r = subprocess.run(["git", "show", f"HEAD:{f}"], cwd=ROOT, capture_output=True, text=True)
            open(os.path.join(SNAP, f), "w").write(r.stdout)
        names = set()
        for t in new_tus:
            names |= set(re.findall(r"\bfunc_[0-9A-F]{8}\b", open(f"src/{t}.c").read()))
            os.remove(os.path.join(SNAP, "src", t + ".c"))
            shutil.rmtree(os.path.join(SNAP, "asm", "nonmatchings", t), ignore_errors=True)
        for t in head_tus:
            hv = subprocess.run(["git", "show", f"HEAD:src/{t}.c"], cwd=ROOT, capture_output=True, text=True).stdout
            if any(re.search(r'INCLUDE_ASM\("[^"]+",\s*%s\)' % n, hv) for n in names) and t not in reverted:
                print(f"revert {t}: split parent")
                reverted.append(t)
                open(os.path.join(SNAP, "src", t + ".c"), "w").write(hv)
                copy(os.path.join(SNAP, "build", "head_nonmatchings", t), os.path.join(SNAP, "asm", "nonmatchings", t))
        reverted.extend(new_tus)

    while True:
        bad, why = first_bad(SNAP)
        if bad is None:
            break
        if "multiple definition" in why or (bad in new_tus and not layout_reverted):
            print(f"revert TU layout: {why.splitlines()[-1] if why else bad}")
            layout_reverted = True
            revert_layout()
            continue
        if bad in reverted or bad == "?":
            sys.exit(f"cannot fix snapshot: {bad}: {why}")
        print(f"revert {bad}: {why}")
        reverted.append(bad)
        r = subprocess.run(["git", "show", f"HEAD:{rel_src(bad)}"], cwd=ROOT, capture_output=True, text=True)
        if r.returncode:
            sys.exit(f"{bad} is new and does not match: {why}")
        open(os.path.join(SNAP, rel_src(bad)), "w").write(r.stdout)
        head = os.path.join(SNAP, "build", "head_nonmatchings", rel_asm(bad)[len("asm/nonmatchings/"):])
        copy(head, os.path.join(SNAP, rel_asm(bad)))
    kept = [t for t in tus if t not in reverted]
    print("snapshot OK; kept", len(kept), "reverted", reverted)
    sh("make progress", SNAP)
    print(sh("make progress", SNAP).stdout.strip().split("\n")[-3:])
    if "--stage" in sys.argv:
        # stage exactly the files the verified snapshot was built from
        sh("python3 tools/asm_pack.py pack", SNAP)
        sh("python3 tools/dashboard.py", SNAP)
        st = sh("git status --porcelain -uall", SNAP).stdout.splitlines()
        n = 0
        for l in st:
            path = l[3:]
            full = os.path.join(SNAP, path)
            if os.path.islink(full) or not os.path.exists(full):
                if l[:2].strip() == "D":
                    sh(f"git rm -q --cached -- {path}", ROOT, check=False)
                continue
            h = sh(f"git hash-object -w -- {full}", ROOT).stdout.strip()
            mode = "100755" if os.access(full, os.X_OK) else "100644"
            sh(f"git update-index --add --cacheinfo {mode},{h},{path}", ROOT)
            n += 1
        print(f"staged {n} files from the snapshot")
    return 0


if __name__ == "__main__":
    sys.exit(main())
