"""Shared compiler configuration for the build and the matching tools."""
import os
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC1 = os.environ.get("GAME_CC1") or os.path.join(ROOT, "tools", "gcc-2.8.1", "cc1")
CC1_FLAGS = "-quiet -O2 -G8 -mgas -msplit-addresses -mgpopt -msoft-float -mips1 -mcpu=3000 -fno-builtin -g0 -w"
CPP_FLAGS = ["-Iinclude", "-Isrc", "-Isrc/lib","-undef", "-nostdinc", "-D_LANGUAGE_C",
             "-DMIPSEL", "-D__GNUC__=2", "-Dmips", "-D__mips__", "-Dpsx",
             "-D_PSYQ", "-D_MIPSEL", "-DLANGUAGE_C"]
AS_FLAGS = ["-EL", "-march=r3000", "-mtune=r3000", "-no-pad-sections", "-O1", "-Iinclude"]


# PsyQ library objects (src/lib/): GCC 2.7.2, no gp, ASPSX fills the final
# delay slot (as -O2) and pads each object's .text to 16 bytes (docs/LIBS.md).
LIB_CC1 = os.environ.get("LIB_CC1") or os.path.join(ROOT, "tools", "gcc-2.7.2", "cc1")
# No -fno-builtin: CD_cachefile and CD_newmedia have inlined strcpy calls (docs/LIBS.md)
LIB_CC1_FLAGS = "-quiet -O2 -G0 -mgas -mips1 -mcpu=3000 -g0 -w"
if os.environ.get("LIBCSE") == "no":
    LIB_CC1_FLAGS += " -fno-rerun-cse-after-loop"
LIB_AS_FLAGS = ["-EL", "-march=r3000", "-mtune=r3000", "-O2", "-Iinclude"]
# Experimental (LIBPROFILE=fill): GCC without delayed-branch scheduling and
# ASPSX-style delay slot filling in maspsx, GNU as -O1.
if os.environ.get("LIBPROFILE") == "fill":
    LIB_CC1_FLAGS += " -fno-delayed-branch"
    LIB_AS_FLAGS = ["-EL", "-march=r3000", "-mtune=r3000", "-O1", "-Iinclude"]
MASPSX_FILL = os.environ.get("LIBPROFILE") == "fill"


def tu_name(src):
    """Name of a source file in ref/tu_layout.txt: path below src/ (src/lib/ for
    the libraries) without `.c`. Copies elsewhere are found by the end of their path."""
    path = os.path.splitext(os.path.abspath(src))[0]
    names = [l.split()[0] for l in open(os.path.join(ROOT, "ref", "tu_layout.txt")) if l.strip()]
    hits = [n for n in names if path.endswith("/" + n)]
    if not hits:
        hits = [n for n in names if os.path.basename(n) == os.path.basename(path)]
    return hits[0] if len(hits) == 1 else None


def is_lib(src):
    return "/lib/" in os.path.abspath(src).replace(ROOT, "") or (tu_name(src) or "").startswith("lib")


def profile(src):
    """(cc1, cc1 flags, as flags) for a source file."""
    if is_lib(src):
        # LIBXFLAGS="bios.c:-fno-strength-reduce,sys.c:..." (experiments: extra
        # cc1 flags by file name)
        extra = ""
        base = os.path.basename(src)
        for item in os.environ.get("LIBXFLAGS", "").split(","):
            if ":" in item:
                lib, fl = item.split(":", 1)
                if base.startswith(lib + "_") or base == lib:
                    extra += " " + fl
        return LIB_CC1, LIB_CC1_FLAGS + extra, LIB_AS_FLAGS
    return CC1, CC1_FLAGS, AS_FLAGS


def gval(flags):
    for f in flags.split():
        if f.startswith("-G"):
            return f
    return "-G0"


def compile_c(src, obj, cc1=None, flags=None, workdir=None, as_flags=None):
    """cpp | cc1 | maspsx | as. Returns error text or None. Compiler, flags
    and assembler flags default to the profile of src (game or library)."""
    p_cc1, p_flags, p_as = profile(src)
    cc1, flags, as_flags = cc1 or p_cc1, flags or p_flags, as_flags or p_as
    workdir = workdir or os.path.dirname(obj)
    pre = subprocess.run(["cpp", "-P", *CPP_FLAGS, src], capture_output=True, text=True, cwd=ROOT)
    if pre.returncode:
        return "cpp failed:\n" + pre.stderr
    s1 = os.path.join(workdir, "cc1.s")
    c = subprocess.run([cc1, *flags.split(), "-o", s1], input=pre.stdout,
                       capture_output=True, text=True, cwd=ROOT)
    if c.returncode:
        return "cc1 failed:\n" + c.stderr
    s2 = os.path.join(workdir, "as.s")
    fill = ["--fill"] if (MASPSX_FILL and cc1 == LIB_CC1) else []
    m = subprocess.run(["python3", os.path.join(ROOT, "tools", "maspsx.py"), *fill, gval(flags), s1],
                       capture_output=True, text=True)
    if m.returncode:
        return "maspsx failed:\n" + m.stderr
    out = m.stdout
    if p_cc1 == LIB_CC1:
        # ASPSX pads a library object's .rodata to 16 bytes from its start,
        # like .text (the zero words after the last jump table of prnt,
        # SpuSetVoiceAttr and SsSetTickMode; docs/LIBS.md)
        out += "\n\t.section\t.rodata\n\t.balign\t16\n"
    open(s2, "w").write(out)
    a = subprocess.run(["mips-linux-gnu-as", *as_flags, gval(flags), "-o", obj, s2],
                       capture_output=True, text=True, cwd=ROOT)
    if a.returncode:
        return "as failed:\n" + a.stderr
    return None
