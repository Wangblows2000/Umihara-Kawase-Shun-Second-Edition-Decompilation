"""Shared compiler configuration for the build and the matching tools."""
import os
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC1 = os.path.join(ROOT, "tools", "gcc-2.8.1", "cc1")
CC1_FLAGS = "-quiet -O2 -G8 -mgas -msplit-addresses -mgpopt -msoft-float -mips1 -mcpu=3000 -fno-builtin -g0 -w"
CPP_FLAGS = ["-Iinclude", "-Isrc", "-undef", "-nostdinc", "-D_LANGUAGE_C",
             "-DMIPSEL", "-D__GNUC__=2", "-Dmips", "-D__mips__", "-Dpsx",
             "-D_PSYQ", "-D_MIPSEL", "-DLANGUAGE_C"]
AS_FLAGS = ["-EL", "-march=r3000", "-mtune=r3000", "-no-pad-sections", "-O1", "-Iinclude"]


def gval(flags):
    for f in flags.split():
        if f.startswith("-G"):
            return f
    return "-G0"


def compile_c(src, obj, cc1=CC1, flags=CC1_FLAGS, workdir=None):
    """cpp | cc1 | maspsx | as. Returns error text or None."""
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
    m = subprocess.run(["python3", os.path.join(ROOT, "tools", "maspsx.py"), s1],
                       capture_output=True, text=True)
    if m.returncode:
        return "maspsx failed:\n" + m.stderr
    open(s2, "w").write(m.stdout)
    a = subprocess.run(["mips-linux-gnu-as", *AS_FLAGS, gval(flags), "-o", obj, s2],
                       capture_output=True, text=True, cwd=ROOT)
    if a.returncode:
        return "as failed:\n" + a.stderr
    return None
