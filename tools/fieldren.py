#!/usr/bin/env python3
"""Rename struct fields by type, with clang's AST to find every use.

  fieldren.py MAP [FILE.c ...]    MAP lines: `Type.old new` (# comments)

The type is the typedef (or struct tag) that declares the field. The
declaration and every access in the given files (default: all of src/) are
changed, also inside macros and headers. `Type.old` that is never seen is an
error and nothing is written.
"""
import collections
import glob
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CLANG = ["clang", "-target", "i386-linux-gnu", "-std=gnu89", "-fsyntax-only", "-w", "-ferror-limit=0", "-fno-builtin",
         "-nostdinc", "-Iinclude", "-Isrc", "-Isrc/lib", "-Wno-everything", "-Xclang", "-ast-dump=json"]


def ast(path, extra):
    r = subprocess.run(CLANG + extra + [path], capture_output=True, text=True)
    if not r.stdout:
        sys.exit(f"{path}: clang failed\n{r.stderr[:2000]}")
    return json.loads(r.stdout)


class Walk:
    """Fields {id: (record, name)}, their places and all member accesses."""

    def __init__(self, tree):
        self.file = None
        self.record = {}        # record id -> name
        self.decl = {}          # field id -> (record id, name, file, offset, length)
        self.uses = []          # (field id, file, offset, length)
        self.node(tree, None)

    def loc(self, d):
        """Resolve a location in dump order (clang omits a repeated file)."""
        if not isinstance(d, dict):
            return None
        out = None
        for key in ("spellingLoc", "expansionLoc"):
            if key in d:
                p = self.loc(d[key])
                out = out or p
        if out:
            return out
        if "file" in d:
            self.file = d["file"]
        if "offset" in d:
            return (self.file, d["offset"], d.get("tokLen", 0))
        return None

    def node(self, n, rec):
        place = self.loc(n.get("loc", {}))
        rng = n.get("range", {})
        self.loc(rng.get("begin", {}))
        end = self.loc(rng.get("end", {}))
        kind = n.get("kind")
        if kind == "RecordDecl":
            rec = n["id"]
            if n.get("name"):
                self.record.setdefault(rec, n["name"])
        elif kind == "FieldDecl" and n.get("name") and place:
            self.decl[n["id"]] = (rec, n["name"], *place)
        elif kind == "MemberExpr" and "referencedMemberDecl" in n and end:
            self.uses.append((n["referencedMemberDecl"], *end))
        elif kind == "TypedefDecl":
            def find(t):
                d = t.get("decl", {})
                if d.get("kind") == "RecordDecl":
                    self.record[d["id"]] = n["name"]
                own = t.get("ownedTagDecl", {})
                if own.get("kind") == "RecordDecl":
                    self.record[own["id"]] = n["name"]
                for c in t.get("inner", []):
                    if t.get("kind") in ("ElaboratedType", "RecordType", "TypedefType"):
                        find(c)
            for c in n.get("inner", []):
                if c.get("kind") in ("ElaboratedType", "RecordType"):
                    find(c)
        for c in n.get("inner", []):
            self.node(c, rec)


def load(path):
    out = {}
    for n, line in enumerate(open(path), 1):
        p = line.split("#")[0].split()
        if not p:
            continue
        if len(p) != 2 or "." not in p[0]:
            sys.exit(f"{path}:{n}: expected `Type.old new`")
        out[tuple(p[0].split("."))] = p[1]
    return out


def main(argv):
    os.chdir(ROOT)
    sys.setrecursionlimit(20000)
    ren = load(argv[0])
    paths = argv[1:] or sorted(glob.glob("src/**/*.c", recursive=True))
    edits = collections.defaultdict(dict)
    seen = set()
    # the drafts in NON_MATCHING blocks count too
    jobs = [(p, x) for p in paths for x in ([], ["-DNON_MATCHING"]) if not x or "NON_MATCHING" in open(p).read()]
    for path, extra in jobs:
        tree = ast(path, extra)
        w = Walk(tree)
        fields = {}
        have = collections.defaultdict(set)
        for fid, (rec, name, f, off, n) in w.decl.items():
            key = (w.record.get(rec, "?"), name)
            have[key[0]].add(name)
            if key in ren:
                fields[fid] = key
                edits[os.path.relpath(f)][off] = (name, ren[key])
                seen.add(key)
        for (t, old), new in ren.items():
            if old in have[t] and new in have[t] and (t, new) not in ren:
                sys.exit(f"{path}: {t} already has a field {new}")
        for fid, f, off, n in w.uses:
            if fid in fields:
                key = fields[fid]
                edits[os.path.relpath(f)][off] = (key[1], ren[key])
    miss = [f"{t}.{o}" for t, o in ren if (t, o) not in seen]
    if miss:
        sys.exit("no such field: " + " ".join(miss))
    out = {}
    for f, ed in edits.items():
        s = open(f, "rb").read()
        for off in sorted(ed, reverse=True):
            old, new = (x.encode() for x in ed[off])
            if s[off:off + len(old)] != old:
                sys.exit(f"{f}: offset {off} is {s[off:off + 20]!r}, not {old!r}")
            s = s[:off] + new + s[off + len(old):]
        out[f] = s
    for f, s in out.items():
        open(f, "wb").write(s)
    print(f"{len(ren)} fields renamed, {sum(map(len, edits.values()))} places in {len(out)} files")


if __name__ == "__main__":
    main(sys.argv[1:])
