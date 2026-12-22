#!/usr/bin/env python3
"""Cross references for a symbol in the C sources.

  xref.py SYMBOL...     every function that uses it, with file and line
  xref.py --calls FUNC  functions that FUNC calls
"""
import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HEAD = re.compile(r"^(?![#\s/*{}]|typedef|struct|extern|return)[\w \t\*]*?\b(\w+)\s*\([^;]*$")


def files():
    return sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.c"), recursive=True))


def scan():
    """Yield (file, line number, enclosing function, text)."""
    for path in files():
        cur = "(file scope)"
        for n, line in enumerate(open(path), 1):
            m = HEAD.match(line)
            if m:
                cur = m.group(1)
            yield os.path.relpath(path, ROOT), n, cur, line.rstrip("\n")
            if line.startswith("}"):
                cur = "(file scope)"


def main(argv):
    if argv[:1] == ["--calls"]:
        out = []
        for _, _, cur, text in scan():
            if cur == argv[1]:
                out += [w for w in re.findall(r"\b(\w+)\s*\(", text) if w != cur]
        skip = {"if", "while", "for", "switch", "return", "sizeof"}
        print("\n".join(dict.fromkeys(w for w in out if w not in skip)))
        return
    for sym in argv:
        pat = re.compile(r"\b%s\b" % re.escape(sym))
        print("== " + sym)
        for path, n, cur, text in scan():
            if pat.search(text) and not text.lstrip().startswith(("*", "/*")):
                print(f"{path}:{n} [{cur}] {text.strip()[:110]}")


if __name__ == "__main__":
    main(sys.argv[1:])
