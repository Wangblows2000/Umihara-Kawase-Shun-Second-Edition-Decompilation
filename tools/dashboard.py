#!/usr/bin/env python3
"""Rewrite the README dashboard block from progress.csv (written by
`make progress`) and the SHA-1 of the built executable."""
import csv
import datetime
import hashlib
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHA1 = "c963181767813564e494bc3423de3b65ef6194e1"
GAME_END = 0x800502E0


def bar(p, w=20):
    n = int(round(p * w))
    return "`" + "█" * n + "░" * (w - n) + "`"


def main():
    rows = list(csv.DictReader(open(os.path.join(ROOT, "progress.csv"))))
    hand = [r for r in rows if r["status"] == "handwritten"]
    groups = [("game code", lambda v: v < GAME_END), ("PsyQ libraries (C)", lambda v: v >= GAME_END)]
    lines = ["| Module | Matched code | Bytes | Functions | Remaining |",
             "| ------ | ------------ | ----- | --------- | --------- |"]
    tot = [0, 0, 0, 0]

    def row(name, db, tb, df, tf, bold=False):
        p = db / tb if tb else 0
        nm = f"**{name}**" if bold else name
        return f"| {nm} | {bar(p)} {100 * p:.2f}% | {db:,} / {tb:,} | {df:,} / {tf:,} | {tf - df:,} |"
    for name, f in groups:
        sel = [r for r in rows if f(int(r["vram"], 16)) and r["status"] != "handwritten"]
        done = [r for r in sel if r["status"] == "matching"]
        db = sum(int(r["size"], 16) for r in done)
        tb = sum(int(r["size"], 16) for r in sel)
        lines.append(row(name, db, tb, len(done), len(sel)))
        for i, x in enumerate((db, tb, len(done), len(sel))):
            tot[i] += x
    lines.append(row("Total C", *tot, bold=True))
    hb = sum(int(r["size"], 16) for r in hand)
    lines.append(row("Hand-written assembly", hb, hb, len(hand), len(hand)))
    now = datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%d %H:%M:%SZ")
    exe = os.path.join(ROOT, "build", "SLPS_025.49")
    ok = os.path.exists(exe) and hashlib.sha1(open(exe, "rb").read()).hexdigest() == SHA1
    block = ["<!-- dashboard:start -->", "",
             f"_Verified progress, updated {now} (`python3 tools/dashboard.py`)._", ""]
    block += lines
    block += ["", "Functions count as matched only when they are compiled from C and the "
              "linked executable is byte-identical to the original. Functions that were "
              "hand-written assembly in the original PsyQ libraries (kernel call stubs, kernel "
              "patches, startup code, setjmp, the VLC decoder) have commented sources in "
              "`src/lib/asm/` and are listed on their own row, never as C.", "",
              f"- Executable SHA-1 (`build/SLPS_025.49`): **{'OK' if ok else 'MISMATCH'}** — {now}",
              "", "<!-- dashboard:end -->"]
    p = os.path.join(ROOT, "README.md")
    txt = open(p).read()
    a = txt.index("<!-- dashboard:start -->")
    b = txt.index("<!-- dashboard:end -->") + len("<!-- dashboard:end -->")
    open(p, "w").write(txt[:a] + "\n".join(block) + txt[b:])
    print("\n".join(lines))


if __name__ == "__main__":
    main()
