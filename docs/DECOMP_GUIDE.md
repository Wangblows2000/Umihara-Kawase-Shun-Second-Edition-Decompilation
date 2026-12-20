# Decompilation workflow (SLPS-02549)

## Toolchain (verified)
- Compiler: **GCC 2.8.1 cc1** (PsyQ cc1psx equivalent), built from GNU sources
  (`tools/build_gcc.sh`). Flags: `-O2 -G8 -mgas -msplit-addresses -mgpopt`.
- Assembler: GNU as (`mips-linux-gnu-as -EL -march=r3000 -O1`) behind
  `tools/maspsx.py`, which emulates PsyQ ASPSX quirks.
- Game code: `0x8001164C..0x800502E0` (529 functions, `src/code_*.c`).
  PsyQ libraries: `0x800502E0..0x80067164` (still `asm/lib/text.s`).

## Per-function loop
1. Read `asm/nonmatchings/<tu>/<func>.s`.
2. Replace `INCLUDE_ASM("asm/nonmatchings/<tu>", <func>);` in `src/<tu>.c`
   with C.
3. `python3 tools/fdiff.py <func> src/<tu>.c` — side-by-side diff against the
   original bytes (`-q` = score only). Links the whole TU at its real
   address, so jump tables / rodata are checked too ("RODATA DIFF").
4. On MATCH: delete `asm/nonmatchings/<tu>/<func>.s` (and any rodata `.s`
   whose `INCLUDE_RODATA` line you removed because the C now emits it).
5. Cannot match after real effort: keep the INCLUDE_ASM and put the best C in
   `#ifdef NON_MATCHING ... #else INCLUDE_ASM(...); #endif`. Never commit a
   C body that does not match outside `NON_MATCHING`.
6. `make` (full build) must still print `OK`.

## Matching rules learned so far
- **gp-relative vs absolute globals (ASPSX)**: `%gp_rel(X)($gp)` access means
  the TU *defines* X: write a tentative definition `short X;` (no `extern`,
  no initializer) near the top of the TU. `%hi/%lo` access to a small scalar
  means `extern T X;`. The same variable is gp in its own TU and absolute
  elsewhere. Large objects (> 8 bytes, arrays of unknown size) are always
  `%hi/%lo` (address split into `lui/addiu`).
- Scalars accessed absolutely appear as `lui $r,%hi(X); lw $r,%lo(X)($r)`
  (load) and `lui $at,%hi(X); sw $r,%lo(X)($at)` (store): declare a plain
  `extern` scalar, not an array/struct member.
- `addu $a,$b,$zero` is just `move`. `sll 16; sra 16` = `short` cast.
- Switch jump tables are emitted by the C: remove the matching
  `INCLUDE_RODATA(..., jtbl_XXXXXXXX);` line and its `.s` when the function
  matches; case bodies appear in source order.
- String literals likewise replace `INCLUDE_RODATA` string items, but only
  when the item belongs to the function (check address order).
- Variables: name unknown globals `D_<ADDR>` exactly (fdiff/linker resolve by
  name). Struct field names `unkXX` by offset until understood.
- Signature/arg types: `sll a,16; sra a,16` at entry = `short` param.

## Tricks found by agents (round 1)
- `-msoft-float` is part of the original flags (changes loop.c hoisting).
- ASPSX puts a load-delay nop *after* a label; maspsx emulates it.
- Absolute access with a non-`$at` base register (`lui $v0; sh %lo(X)($v0)`,
  or `addiu sY, vX, %lo`) => `extern T X[];` and `X[0]`.
- gcc 2.8 does not reload a global after a store to a different global, but
  does after a store through a pointer. Code that is "inlined" without a
  reload => `static inline` helper (non-static `inline` defers output to
  end of file and breaks function order).
- `short` loop counters compared with `bne` => `i != N`; `<` gives `slti`.
- K&R parameter declarations (`f(a) short a;`) sign-extend at each use.
- `j` back to the function's own start = `goto` loop at top.
- Chained assignments `a = b = c = 0` store right to left.
- Ternary vs if/else changes branch layout; try both. `goto` can force
  block order.
- `(c1 != 0) | (c2 != 0)` gives the sltu/sltu/or sequence.
- A 1-insn `j`/`jal` target diff usually means an earlier function in the
  same TU has the wrong size.
- Short params are extended lazily at first use; `(i + 1) << 3` avoids an
  extension that `(i + 1) * 8` emits.
- Division by a variable: maspsx emits the ASPSX order
  `div $0,a,b; bnez b; nop; break 7` (+ the -1/0x80000000 check for signed).
  A `nop` between `mflo` and its first use (14 of ~300 sites in the game) is
  not produced by maspsx; get it from the C (e.g. a separate statement or a
  different temp type) rather than editing the tools.
- fdiff of a file still in `#ifdef NON_MATCHING` form tests the asm branch;
  test the C with promote.py or a copy that has the C branch inlined.
- PsyQ names: see docs/psyq_symbols.txt (425 library functions).
- Helper: `tools/promote.py src/<tu>.c` re-tests NON_MATCHING blocks and
  promotes those that now match.

## Progress
`make progress` (ELF based; asm functions carry a `.NON_MATCHING` marker).
