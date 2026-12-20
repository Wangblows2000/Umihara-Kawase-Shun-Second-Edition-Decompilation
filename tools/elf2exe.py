#!/usr/bin/env python3
"""Convert linked ELF to a PS-X EXE image (header + text) padded like the original."""
import subprocess
import sys

elf, ref, out = sys.argv[1:4]
tmp = out + ".raw"
subprocess.check_call(["mips-linux-gnu-objcopy", "-O", "binary", elf, tmp])
data = bytearray(open(tmp, "rb").read())
size = len(open(ref, "rb").read())
if len(data) < size:
    data += b"\0" * (size - len(data))
open(out, "wb").write(data)
