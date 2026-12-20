#!/usr/bin/env python3
"""Parse splat asm output into a function table: name, vram, size, words."""
import re
import sys

FUNC_RE = re.compile(r"^(?:glabel|dlabel)\s+(\S+)")
WORD_RE = re.compile(r"/\*\s+([0-9A-F]+)\s+([0-9A-F]{8})\s+([0-9A-F]{8})\s+\*/")


def parse(path):
    funcs = []
    cur = None
    for line in open(path):
        m = FUNC_RE.match(line)
        if m:
            cur = {"name": m.group(1), "vram": None, "words": [], "lines": []}
            funcs.append(cur)
            continue
        if cur is None:
            continue
        m = WORD_RE.search(line)
        if m:
            vram = int(m.group(2), 16)
            if cur["vram"] is None:
                cur["vram"] = vram
            w = bytes.fromhex(m.group(3))
            cur["words"].append(int.from_bytes(w, "little"))
            cur["lines"].append(line.rstrip("\n"))
    return funcs


if __name__ == "__main__":
    for f in parse(sys.argv[1]):
        print(f"{f['name']} {f['vram']:08X} {len(f['words']) * 4:X}")
