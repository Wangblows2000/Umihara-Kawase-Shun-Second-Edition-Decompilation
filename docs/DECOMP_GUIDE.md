# Decompilation guide

How the executable `SLPS_025.49` is rebuilt from C, how to check a change, and what GCC 2.8.1 and
GCC 2.7.2.3 make of the source. All functions match, so use the catalogue in the second half to
understand why a source looks the way it does, to clean code up without breaking the match, or as a
reference for other PsyQ programs. The PsyQ libraries have their own document, [LIBS.md](LIBS.md).

Contents

1. [Toolchain](#1-toolchain)
2. [The build](#2-the-build)
3. [Checking and changing code](#3-checking-and-changing-code)
4. [Rules for the sources](#4-rules-for-the-sources)
5. [How to find the cause of a difference](#5-how-to-find-the-cause-of-a-difference)
6. [Catalogue: types and extension](#6-types-and-extension)
7. [Catalogue: expressions and operand order](#7-expressions-and-operand-order)
8. [Catalogue: addresses, globals and gp](#8-addresses-globals-and-gp)
9. [Catalogue: control flow and delay slots](#9-control-flow-and-delay-slots)
10. [Catalogue: loops](#10-loops)
11. [Catalogue: register allocation](#11-register-allocation)
12. [Catalogue: scheduling](#12-scheduling)
13. [Catalogue: stack frame](#13-stack-frame)
14. [Catalogue: inline functions and macros](#14-inline-functions-and-macros)
15. [Catalogue: the library compiler (GCC 2.7.2.3)](#15-the-library-compiler-gcc-2723)
16. [Dead ends](#16-dead-ends)

## 1. Toolchain

| | game (`src/` except `src/lib/`) | PsyQ libraries (`src/lib/`) |
|---|---|---|
| compiler | GCC 2.8.1 `cc1`, unpatched | GCC 2.7.2.3 `cc1` with `tools/patches/` |
| flags | `-O2 -G8 -mgas -msplit-addresses -mgpopt -msoft-float -mips1 -mcpu=3000 -fno-builtin -g0 -w` | `-O2 -G0 -mgas -mips1 -mcpu=3000 -g0 -w` |
| assembler | `tools/maspsx.py -G8`, then GNU as `-O1` | `tools/maspsx.py -G0`, then GNU as `-O2` |

`tools/build_gcc.sh` builds both compilers from the GNU releases (target `mipsel-unknown-ecoff`)
into `tools/gcc-2.8.1/cc1` and `tools/gcc-2.7.2/cc1`. The preprocessor is the `cpp` of the host.

The game compiler is the plain GNU release. GCC 2.8.0, `-fno-schedule-insns`,
`-fno-rerun-cse-after-loop`, `-fno-strength-reduce` and changed allocation or scheduling priorities
either change nothing or break functions. What the flags are worth in this program (number of the
530 functions whose own code changes):

- without `-msoft-float` 85 differ (loop.c hoists differently);
- without `-msplit-addresses` 289 differ;
- with `-G0` 337 differ;
- with GNU as `-O2` 70 differ: it fills delay slots that the original leaves empty;
- `-mgpopt` and `-fno-builtin` make no difference.

`tools/maspsx.py` rewrites the compiler output so that GNU as emits what ASPSX, the PsyQ assembler,
emitted:

- A variable of up to 8 bytes that the same file *defines* is addressed as `%gp_rel(X)($gp)`. Every
  other variable is absolute (see section 4).
- `move a,b` becomes `addu a,b,$zero`.
- A division by a variable becomes `div $0,a,b; bnez b; nop; break 7`, for signed numbers followed
  by the check for -1 and 0x80000000 with `break 6`. When the next instruction reads the result, a
  `nop` follows the `mflo` or `mfhi`. The `mflo` after a `mult` never gets one.
- A load delay that crosses a label is filled with a `nop` *after* the label.
- Library code (`-G0`) follows an older ASPSX: no `nop` after the division, the load-delay `nop`
  before the label, and the first instruction after a branch that the compiler filled itself never
  moves into the slot of the next branch.

## 2. The build

`make` runs these steps and compares the result with your executable:

1. `tools/cc.py SRC.c OUT.o` compiles one file: `cpp | cc1 | maspsx.py | as`. Compiler and flags
   come from `profile()` in `tools/buildcfg.py`, which selects the library set for `src/lib/`. The
   intermediate files are kept in `build/src/<dir>/<file>.d/` (`cc1.s` is the compiler output,
   `as.s` what GNU as got).
2. `as` assembles `asm/header.s`, `asm/data/57864.data.s` (the whole `.data` section) and the
   library objects that `libs.txt` marks with `s`.
3. `tools/mkld.py` writes the linker script `slps_025.49.ld`. The link order is `tus.txt` for the
   game and `libs.txt` for the libraries: first `.rodata` of all objects, then `.text` of all
   objects, then the data.
4. `ld` links with `undefined_syms_auto.txt`, the addresses of `.bss` variables and of a few places
   inside other data.
5. `tools/elf2exe.py` turns the ELF file into the PS-X EXE `build/SLPS_025.49` and fills it with
   zeros up to the original size.
6. `tools/compare.py` compares it with `iso/SLPS_025.49` and prints `OK` or the first differing
   bytes. `make progress` counts the functions with `tools/progress.py`.

Three things come from your own executable and are never committed. `python3 tools/extract.py`
writes them: it runs splat on `iso/SLPS_025.49`, applies the names of `symbol_addrs.txt`, and
writes the EXE header and the data section (`asm/header.s`, `asm/data/57864.data.s`) and the
reference listings `ref/text_full.s` and `ref/rodata_full.s`. The build needs the first two, the
listings are only for reading. Run it again after renaming symbols by hand in `symbol_addrs.txt`.

Tables:

| file | contents |
|---|---|
| `symbol_addrs.txt` | names of all functions and variables; the single table of names |
| `funcs.txt` | function, address, size (with the padding behind the last function of an object) |
| `tus.txt`, `libs.txt` | source files in link order |
| `undefined_syms_auto.txt` | linker script with addresses of symbols that no object defines |
| `ref/syms.txt` | all symbols with their addresses, used by `fdiff.py` and `rename.py` |
| `ref/tu_layout.txt` | start of `.text` and `.rodata` of each source file, used by `fdiff.py` |

A variable that a C file defines without an initializer becomes a *common* symbol. It never gets
memory of its own: the linker takes the address from the data file or from
`undefined_syms_auto.txt`.

After a change to the split of the source files: edit `tus.txt` or `libs.txt`, run `make`, then
`python3 tools/layout.py`, which reads the linked program and writes `ref/tu_layout.txt` and
`ref/syms.txt`.

`tools/bootstrap.sh` does everything for a fresh clone. `tools/verify_clone.sh [COMMIT]` clones the
repository into `build/vclone` and builds that commit with only the executable and the compilers of
this tree, to show that nothing in the commit is missing.

## 3. Checking and changing code

Run everything from the root of the repository.

### One function: fdiff.py

```sh
python3 tools/fdiff.py PlayerUpdateDoor src/player/player.c
python3 tools/fdiff.py getintr src/lib/libcd/bios.c -q        # only the result
```

It compiles the file, links it at its original address with all other symbols at theirs, and
compares the bytes of the function and of the `.rodata` of the file. The result is `MATCH` or
`DIFF` with a side-by-side disassembly (original left, marked with `*`). Notes:

- `aligned: N` is the real distance: it ignores instructions that are only shifted.
- `RODATA DIFF` means that a jump table, string or constant of the file differs.
- `note: ... linked at ...` means that an earlier function of the file has the wrong size. A single
  differing `jal` or `j` target often has the same cause.
- For experiments copy the file elsewhere and keep its name. Where two files have the same name
  (`pad.c` in libapi and libetc, `sys.c` in libgpu and libcd) the copy also needs the name of the
  directory.

```sh
mkdir -p build/try && cp src/gimmick/water.c build/try/
python3 tools/fdiff.py WaterDraw build/try/water.c
```

`--cc1 PATH` and `--flags "..."` select another compiler. The environment variables `GAME_CC1` and
`LIB_CC1` do the same for all tools and for the build.

### Whole files

```sh
python3 tools/checkc.py src/player/*.c                # every C function of these files
python3 tools/checkc.py -j 8 src/*/*.c src/lib/*/*.c  # everything
python3 tools/report.py                               # all game files, writes reports/
python3 tools/firstdiff.py 5                          # after a failed make: the first 5 that differ
```

`checkc.py` finds functions by name and skips `static inline` functions. For everything it counts
944 functions, one less than `make progress`: `callback` in `src/lib/libcd/bios.c` is
`static inline`. `make` has the last word.

### Reading

```sh
python3 tools/xref.py gFontClut             # every use of a symbol, with function and line
python3 tools/xref.py --calls StageLoop     # what a function calls
python3 tools/getasm.py strcmp              # original disassembly of a function
```

### Names

`rename.py MAP` renames symbols in the sources, tables, documents and the local disassembly. MAP
has one `old new` pair per line, `--dry` only checks it. `fieldren.py MAP [FILE.c ...]` renames
struct fields by type; the lines are `Type.old new`. It uses the syntax tree of clang, so a field
of the same name in another type is not touched. Both write to the sources and refuse a map with
conflicts. Parameters and local variables need no tool.

### The decisions of the compiler: gccdbg.py

```sh
sh tools/build_gcc.sh dbg        # once: GCC 2.8.1 that prints its decisions
sh tools/build_gcc.sh dbg272     # the same for the library compiler
python3 tools/gccdbg.py src/player/player.c PlayerUpdateDoor g
```

The debug compilers are `build/gcc/bdbg/cc1` and `build/gcc/bdbg272/cc1`; they emit the same code
as the normal ones. The third argument selects what is printed:

- `g`: the order of global allocation: pseudo register, references, live length, calls crossed,
  priority and the hard register that it got.
- `l`: the order of local allocation for each basic block, with the same values and the number of
  suggested registers.
- `s`: every choice of both scheduling passes: the instruction and the sorted ready list as
  `uid(pPRIORITY cCLASS lLUID)`. The scheduler works backwards from the end of a block, so an
  instruction that is picked earlier stands later in the code.

The RTL dumps are in `build/gccdbg/<function>/x.i.*` (`cse`, `combine`, `lreg`, `greg`, `sched`,
`sched2`); the numbers of instructions and pseudos are the same as in the printout. For another
pass run the compiler there with another `-d` option on `x.i`: `-dL` writes `x.i.loop`, `-da`
writes all.

## 4. Rules for the sources

### The $gp rule

ASPSX addresses a variable through `$gp` only if the same file defines it and it has at most 8
bytes. So the original instruction shows where a variable was defined:

| original | source |
|---|---|
| `lh $v0,%gp_rel(X)($gp)` | the file defines it: `short X;` near the top, no `extern`, no initializer |
| `lui; lh $v0,%lo(X)($v0)` | `extern short X;` |
| `lui $at; sh $v0,%lo(X)($at)` | a store to such an `extern` scalar |

The same variable is therefore `$gp`-relative in one file and absolute in all others, and a header
must not declare it in a way that hides the definition. Arrays and structs of up to 8 bytes follow
the rule as well. Larger ones are always absolute. The library compiler uses `-G0` and never `$gp`.

### Order in a file

- Functions stand in the order of their addresses. So do constants: string literals, `const` tables
  and jump tables are emitted at the place of their function.
- A constant that only the data section or another file refers to must still stand in its file in
  the right order, usually as a `const` array.
- An `inline` function that is not `static` moves to the end of the object with GCC 2.8.1.

### What counts as acceptable C

A match only counts when the source could have been written like this:

- No inline assembly, no `register ... asm("...")`, no invented prototypes. The only assembly is
  that of the original libraries, [LIBS.md](LIBS.md).
- No statements that exist only to move the allocator: no `x++; x--;`, no loop counter reused as a
  temporary without a meaning, no conditions that are always true.
- Look for the real cause first: types, true prototypes, one variable for several values or several
  variables for one, order of statements, macros and inline functions, duplicated code.
- A few functions keep a small rest without effect, because the machine code shows that it was
  there: a clamp that is overwritten (`_SsVmSetVol`), a loop that runs once (`CollideMove16x32`),
  an unused array in the frame (`GimmickInit`). Each has a comment. Keep the comment when you clean
  up.

Names do not change the code, the types and offsets of struct fields do. After every clean-up check
the whole file: types in a shared header reach all files that include it.

## 5. How to find the cause of a difference

1. *Compare the shape first.* Look at the mnemonics without registers and branch targets. Missing
   or extra instructions, another order of blocks or another frame size have to be solved before
   any register question.
2. *Check the types of what the function touches.* Signedness of globals and struct fields, return
   types and parameters of the functions it calls. A global that is loaded twice (`lhu` and `lh`)
   where the original loads it once usually has the wrong signedness; the file that defines it
   settles the question.
3. *Then the registers.* Run `gccdbg.py ... g`, compare with the registers of the original, and
   find the first pseudo in the list that gets the wrong one. Work out what it lacks: a reference,
   a shorter life, or a conflict with another variable. Then look for a source that has this for a
   natural reason. The usual ones are in section 11.
4. *Then the order inside a block.* `gccdbg.py ... s` shows the ready list where two instructions
   tie. See section 12.

Signs that point to a cause:

| in the original | usual cause |
|---|---|
| the same odd register in two places far apart | one variable with both uses |
| a variable changes its register in one region | another variable was used there |
| two groups of differences that do not improve one by one | one common cause; try the changes together |
| `s`-registers swapped, code the same | references or live length, section 11 |
| a constant or address built again at each use | duplicated code or a `goto` loop, sections 9 and 10 |
| the frame is 8 bytes larger | an unused variable, an array size or a left-over pseudo, section 13 |

## 6. Types and extension

A `short` lives in a 16-bit pseudo register (HImode). It is extended where an `int` is needed, and
combine then merges or drops many of these extensions.

| in the original | in the source |
|---|---|
| `sll x,16; sra x,16` of an argument at its first use | the parameter is `short` |
| `sll; sra` after a `jal` | the prototype returns `short`. Without it: `int`, or no prototype |
| `addu s0,v0,zero; sll v0,s0,16` after a call | callee returns `short`, result kept in a `short` |
| `andi x,0xFF` or `0xFE` before a call | the callee takes `unsigned char`; do not write a mask |
| argument is passed without narrowing | the callee was defined in K&R style or had no prototype at the call |
| argument with `sra` instead of `srl` | no prototype in scope at the call |
| `andi x,0xFFFF` on every pass of a loop | the index is `unsigned short` |
| `lh` in one place, `lhu` of the same field in another | `short` field, one use needs the sign, the other one only the low bits |
| `lh; srl 15; andi 1` next to `lhu; andi 0x7FFF` | `(s->f & 0x8000) != 0` and `s->f & 0x7FFF` on a `short` field, no bit field |
| `andi t,a0,0xFFFF; srl 12; andi 1` next to `sll a0,16; srl 31` | one `short` parameter tested with `(p & 0x1000) != 0` and `(p & 0x8000) != 0` |
| `sll x,16; srl x,31` | `(x << 16) < 0`, or a `short` tested for its sign. `(x >> 15) & 1` gives `sra; andi` |
| `sll x,16; bgez` twice for the same value | `(char)(x >> 8) < 0` once: it is not shared with `(short)x < 0` |
| `lhu; addiu; sb` | `u16 v = t->u - 0x80; p->u0 = v;` from a halfword. Written in one expression it becomes `lbu` |
| `addiu x,-0x80` before a `sb` | `short` or `int` in between. A `u16` variable or no temporary gives `addiu x,0x80` |
| `lh; sll/sra` missing in front of `div` or an index | the value was in a variable with only one assignment, from a `u8` load for instance |
| `and` with `li -16` | the upper bits are not known to be zero. After a `lhu` in the same expression it is `andi 0xFFF0` |
| `xor v0,a1,v0; bgez; move a1,v0` and a `sb v0` | the accumulator is `u_char` (`_card_format`) |

More rules:

- `short / constant` is computed as a `short`: the quotient gets `sll; sra`. If the original uses
  the raw quotient, cast the whole term, `n = (short)(a / 96 - b / 96 + 1) * (short)(...)`. Write
  the rest as `x % 96`; `x - x / 96 * 96` keeps the extension of the quotient.
- `v = x - y` with a `short` `v` is narrowed, and the sign extension of `y` is lost. With
  `x -= y; v = x;` it stays.
- A store to a `short` field narrows the whole expression. Compute it in an `int` first if the
  original has `lh` with an `andi`.
- `(u16)a < g` with a `u16` global is a 16-bit compare, so `g` is loaded as 16 bits. An `int`
  product with the same value then needs an `andi 0xFFFF`; a 16-bit product,
  `u16 i = x + (u16)y * g;`, does not (`ObjectFindSpawnSpot`).
- An `unsigned short` that takes the result of a call is a plain copy, without `andi`, and it may
  move into the delay slot of the next call. The copy to an `int` stays right after the call.
- `(short)r == 0` of a `u16` becomes `andi 0xFFFF`, `(short)r != 1` keeps `sll; sra`.
- `x == -1 || x == 0` becomes one unsigned compare, `x + 1 < 2`. Two separate `if`s do not.
- `if (v) v += (v >= 0) ? -1 : 1;` needs only one `lh` of a global.
- A parameter that comes on the stack and is loaded at the entry of the function is `short` or
  `char`.
- `(short_v & 0x3FFF) | 0x8000 | (i & ~0xFFFF)`: 0x8000 does not fit a `short`, so its `ori` goes
  to the other operand; 0x4000 stays with the variable. This tells `short` from `u16`.
- `(flags & 0xFF3F) | m`: with a signed `short` the `and` comes first, with `u16` the order is
  reversed.
- The result of `k + 1` is passed to a `short` parameter without `sll; sra`: it was stored in a
  `short` first, not in an `int`.
- A parameter that is extended only at one late use can be an `int` with a cast there
  (`PistonDrawCap`).

## 7. Expressions and operand order

| in the original | in the source |
|---|---|
| `addu d,idx,base` or `addu d,base,idx` | see "Index first or base first" below |
| `addiu t,b,-c; subu d,a,t` | `a + c - b`. fold turns `(a + c) - b` into `a - (b - c)` and the other way round |
| `addiu t,b,1; addu d,a,t` | `a + 1 + b`. `a + (b + 1)` is reassociated to `(a + 1) + b` |
| `addiu x,6; sll x,8` | `(i + 6) << 8`. `(i << 8) + 0x600` shifts first |
| `sltu; sltu; or` | `(a != 0) \| (b != 0)` |
| stores of `0` from the last field to the first | `a = b = c = 0;` stores from right to left |
| `addu n,bi,n` | the sum went to another variable. `n = bi + n` gives `addu n,n,bi` |
| `negu s,a` before a loop, `addu` inside | `-a + tbl[j]`: the negation is a loop invariant. `tbl[j] - a` is one `subu` |
| `bgez t0; addu t1,t0,zero; addiu t1,t0,0x3FF` | signed `/ 1024` of a value that is still used. If it dies, the add is done in place |
| `bgez a0,1f; addu v0,a0,zero; subu v0,zero,v0` | `x >= 0 ? x : -x`, which the compiler knows as abs. `x < 0 ? -x : x` is a plain branch |
| `sra` of a product once more at each use | `c * 10 / 1024` written at each use; cse shares the product only |
| two `lhu` in the reverse order of the source | combine swapped the `and` when it merged the extensions; load one into a `u_short` first (`trapIntr`) |

Index first or base first:

- `p[i]`, `*(p + i)`, `&a[i][j]` and `(a[i] + j)->f` add in different orders. `N[i][j].f` adds the
  column first, `(&N[i][j])->f` and `(N[i] + j)->f` the row. Try them per field.
- `(&a[i][j])->f` adds the field offset last, in the displacement of the load. `a[i][j].f` may add
  it to the base first (`addiu` of base + K, then `addu`).
- `(T *)(i * 5 + (int)buf)` puts the index first (`MAP_ATTR_PTR` in `gimmick.c`).
- `(CD_dir + dir - 1)->pos` becomes `dir * 44 + (base - 44)`, `CD_dir[dir - 1].pos` multiplies
  `dir - 1`.
- `e = &table[i]; e->clut` computes the shifted index before the `lui; addiu` of the table;
  `table[i].clut` loads the address first.
- cse swaps `base + idx` to `idx + base` when it knows that `base` is constant. Base first with a
  constant table means that cse did not know it at this point, for instance after a label.
- An index first with a table address from outside of the loop means that the source names the
  table, not a local pointer to it.
- combine puts a `short` operand in front of an `int` one. To swap the operands of `xor`, `and` or
  `addu`, change which of them is `short`.
- expand swaps the operands of a commutative operation if the target is the second one: write
  `x + dx0`, not `dx0 + x`, for `x0 = x + dx0` to get the operands in reading order
  (`PegDrawBody`).
- `y + 0x1F > cam` and `cam < y + 0x1F` expand different sides first. This decides ties in the
  scheduler and can change the registers of a whole block (`PegRowDraw`). Try the swap early.

More rules:

- `(short)(a + 1)` and `(short)(t[z] - 0xA0)` stop fold from reassociating the sum.
- A chain on one variable, `t = a; t *= b;`, leaves the register of the product free. To build an
  address completely in the result register, assign it step by step to the result variable.
- `(u_short)f / 128` and `(u_short)f % 128` share one `andi 0xFFFF`. `(u_short)f & 0x7E` is
  narrowed and masks `f` directly.
- `x %= 128` and `x &= 0x7F` reach cse in different forms. Try the modulo when a masked `u_short`
  has a second `andi` or another register (`_spu_note2pitch`).
- `n / 2` of an even value: combine drops the add of the sign bit but leaves a trace (section 13).
  Do not replace it by `n >> 1` (`CardLoadReplay`).
- A shift, `ch << 2`, stays a shift. `ch * 4` can stay a symbolic product until the address is
  complete, and the sum then goes to one register (`dma_execute`).
- `x = c ? 1 : -1` through a temporary and a copy means that the condition reads `x`.
- Constants: `li rX,0xA0` next to `addiu rY,w,-0x60` are plain literals,
  `u0 = 0xA0; u1 = 0xA0 + w;`, with a signed `w`. A `u8` variable gives the same constant twice.

## 8. Addresses, globals and gp

| in the original | in the source |
|---|---|
| `lui r; lh r,%lo(X)(r)`, stores with `lui $at` | an `extern` scalar; the assembler splits the address |
| `lui r; sh s,%lo(X)(r)` with r not `$at` | an array or struct: the compiler splits the address itself |
| the same with offset 0 for a small variable | declared as an array, `extern short X[];` and `X[0]` (`gPlayerCatchProgress` in `ObjectDrawUnmirrored`) |
| `lh %lo(gCameraCenterX)` from a base register | an element of a table, `gCameraXByDepth[DEPTH_FRONT]`: both names have the same address |
| address of one table computed from another | one object: `CD_com_table[4][32]`, not four arrays |
| `lui; addiu` of the same symbol before each of several calls | an inline function that takes the address as a parameter |
| a symbol that no other file uses, close to an array | the array with a constant index folded in: `_spu_RQ[idx - SPU_REG_KEY_ON]` |

- An array reference is expanded in two instructions (`high`, `lo_sum`), a small `extern` scalar in
  one. The code looks the same, but the extra instruction lengthens the life of everything that is
  live across it. This can decide an allocation (`gCameraYByDepth[DEPTH_FRONT]` in
  `FloorPistonDraw`).
- An array element or struct field counts as "in struct" for the alias rules, a scalar does not.
  See section 12.
- Neighbouring small `extern` scalars need one declaration each. As an array they share a base
  register.
- GCC does not load a global again after a store to another global, but it does after a store
  through a pointer. If a reload is missing where a pointer store stands, the code came from an
  inline function or a local copy.
- A reload of a global after a small `if` where the draft reuses the first load: a label has ended
  the search path of cse. Write `if`/`else` with an assignment to a `short` in both arms
  (`CollideMove12x12`).
- A reload of `list[k].f` without a store in front of it means that a global was stored earlier in
  the source and scheduled down (`SpuMalloc`). A field that is kept across a store to `list[]` was
  read into a local before it.
- cse keeps a value from a `const` table across calls (`kDiagonalStepX` in `RopeUpdateAnchors`).
- cse stops relating addresses when a call or label comes between. A pointer that is copied from
  the base of earlier calls (`addu s3,s0,zero`) comes from `p = Table;` written just before the
  loop.
- To avoid a base register that the original does not use, write the fields directly: `s.a.b = x`.
- Separate arrays in the frame keep an `addiu` of their own; in one struct the offsets are folded
  into the displacements (`ExitPictureShow`).

## 9. Control flow and delay slots

Shape of branches:

- `if`/`else`, `?:`, early `return` and `goto` give different layouts. The polarity of the first
  branch shows which arm came first: `bltz` to an arm at the end is `if (v >= 0) ... else ...`.
- `if (c ? A : B)` gives a `beqz` with a `j`.
- `if (!(x = expr))` tests the register of `expr` and copies it to `x` in the delay slot.
- A chain `beq; beq; j default` for two values is a `switch`. A jump table needs five or more
  `case` labels. The blocks of the cases stand in source order, `default` too.
- `do { if (a) { ...; break; } ... } while (0)` puts the then-blocks out of line.
- `li v0,0; bnez v0` with `li v0,1` in the slot is a condition that combine folded. Its taken
  branch is a `goto` (`RopeUpdateAnchors`).
- `cnt--; if (cnt <= 0) break;` and a test `if (cnt <= 0)` after the loop: the jump goes directly
  behind the second test. With `if (--cnt <= 0)` it lands on the second test (`RopeDraw`).
- Two tests of the same flag in a row are joined. If the original keeps both, the first one has an
  assignment inside: `if ((d = x >= a) && r)` (`CollideMove16x32`).
- loop.c moves a block `if (c) { ...; goto X; }` without an inner label behind the loop of `X`.

Merged code: after register allocation jump.c joins identical ends of blocks (cross-jumping). The
original source therefore often has *more* text than the code shows.

- Write identical ends in every arm of an `if` or `switch`; do not share them with a `goto`. The
  code is the same, but the references count for the allocator, and constants and addresses are
  built at each use instead of once before the loop (`StageLoop`, `RopeProbeLure`).
- The copy that comes last in the source survives. Which pair of several identical ends is joined
  depends on small differences: `return CD_read.rcnt = -1;` against an assignment and a `return`
  (`cd_read_retry`).
- If a store after an `if`/`else` uses a base register from inside of the arms, it was written in
  both arms (`_SsVmDoAllocate`).
- If the original does not join two equal ends, they use different variables or pointers
  (`p[stride]` against `p += stride`), or an assignment after the inner `if` separates them.
- A `case` and `default:` with the same body, written twice, give one block but one more assignment
  in the counts (`SpuSetCommonAttr`).
- A constant that is loaded at a join: the variable was set at the end of each arm. It then stays a
  variable with a register or stack slot of its own (`PistonDrawBody`); one assignment behind the
  `if` is folded into the uses. The opposite exists too: one assignment behind the `if` can fill
  the slots of all branches to it and look like many (`CollideMove12x12`).
- `addiu v0,x,-2; andi v0,31; addu s0,v0,zero` and a later extension of `s0`: a `short` that was
  set in two arms by the full expression.
- `*r |= m` keeps the value in the block. `x = *r; *r = x | m;` in both arms makes `x` a variable
  of several blocks and changes the registers of the `or`.

Delay slots (reorg.c):

- A slot is first filled from the code before the branch. The search backwards stops at labels.
- A value computed just before an `if` can go into the slot of its branch; as the first statement
  inside of the arm it cannot.
- A branch out of a loop is predicted as not taken, so its slot is filled from the fall-through
  path; other forward branches take it from the target. A fall-through fill where the draft takes
  the target points to a real loop, also `do { } while (0)`. In a `for` loop a skip to the end of
  the body is predicted as taken.
- An empty slot of a `jal` is filled by a search forward, across other calls too. A constant can so
  appear long before its place in the source.
- A volatile access stops the search. An empty slot can so mean one `volatile` too many (`_spu_t`).
- To keep a volatile store out of the slot of a `jalr`, store through a computed pointer.

## 10. Loops

- `for` and `while` copy the exit test in front of the loop, except when a declaration (block note)
  or another statement stands between the start of the body and the test.
  `do { if (c) { body } else break; } while (d);` keeps the test at the top. For a
  `for (;;)` with a `break`, a real local declared in the body stops the rotation.
- `while (1) { ...; if (done) { clean up; return r; } }` lets the exit code share an address that
  loop.c moved out. With the `return` behind the loop the address is built again (`CdReadSync`).
- The place of the exit test decides the layout: `for (;; r++) { if (r >= 8) return 0; ... }` moves
  the exit block out of line (`_card_format`).
- `!=` as the condition gives `bne`, `<` gives `slti`.
- A `goto` loop and a `for` loop can give the same code but other registers: only real loops have
  weights (section 11) and move invariants out. If the original loads constants or addresses again
  in each pass, it may be a `goto` loop. More often the cause is a count, see below.
- A `j` to the start of the function is a `goto` to a label at the top.
- `for (i = sum = 0; ...)` copies `i` from `sum`. The order in `for (xx = x, i = 0; ...)` decides
  whether the counter can take the register of a parameter that dies there.
- A counter in the register of a value that dies just before the loop: the source used one variable
  for both. The same holds for `i *= 8` after a loop.
- A copy in the slot of the entry branch and again in the slot of the loop branch is the first
  statement of a `do` loop: `do { prev = cur; ... }`.
- Edge detection of the pad, `lw v1; nor v0,zero,s; addu s,v1; and`, is
  `trigger = gPadRaw & ~pad; pad = gPadRaw; if (trigger & mask) break;`.

Invariants (loop.c): a value is moved out if `threshold * savings * life >= insn_count`. The dump
`x.i.loop` shows it as `moved to` or `not desirable`.

- Each move lowers the threshold by 3, and an insn that was moved out of an inner loop counts
  double in the next one. So one global that moves out of all levels keeps the next candidates
  inside. A draft that copies the global to a local before the loop loses this effect. Use the
  global itself in the loop (`RopeFindCorner`).
- A load or address right before the label of a loop can be the work of loop.c, not of the source.
- `insn_count` includes code that is joined later. If a draft moves out a constant that the
  original builds at each use, copies of common ends are missing (`StageLoop`).
- `*(T + i)` and `T[i]` create address and index in another order, which changes the life of the
  address.
- A value that moves out of the inner loop only comes from a variable that is set after a
  conditional jump and used in another block: `ot = gOtLiftFront;` in the outer loop, then
  `AddPrim(&ot[gDrawBufferIndex], p)` in the inner one (`LiftDrawFrontWall`). The base must be the
  variable; `ot = &gOtLiftFront[i]` does not work.
- An expression that is written at each use can be moved out as a value of its own and spilled as a
  word (`poly->y0 = bottom + topOffset` in `WaterDraw`).
- Computing into the locals first and then storing them, `l = l * l / K; r = r * r / K;`, against
  storing the expressions decides which constants move out of the loop (`_SsVmSetSeqVol`).

Pointers and strength reduction:

- `sX = p` copied after a loop address was moved out is a reduced `p[count]`, not a pointer
  variable (`DataUnpack`).
- Two registers that step through the same array, one of them passed to a call, are
  `p->f = x; AddPrim(ot, p++);` (`RopeDraw`).
- cse1 does not follow a jump over the end of a loop. If the original loads a value again behind an
  inner loop, or does not, change the form of that loop.

## 11. Register allocation

Local allocation handles pseudos that live in one block; it runs first. Global allocation handles
the rest in the order of the priority

    floor_log2(refs) * refs / live_length * 10000 * size

Equal priorities go to the pseudo with the lower number, that is the one created first. Each pseudo
takes the first free register that it prefers, else the lowest free one. A reference in a loop
counts `depth + 1` times. References and life are counted before cross-jumping and before dead
branches are removed. `gccdbg.py ... g` prints everything needed.

To raise a variable (more references or a shorter life):

- use one variable for values that share a register in the original, for instance a loop counter
  that is used again as an index, or the variables of a first loop in the second (`SpriteSetLoad`);
- write code that is the same in all arms, or duplicate `case` bodies (section 9);
- set a variable at the end of each arm instead of once at the join;
- use a `for`, `while` or `do { } while (0)` instead of `goto`. The last one adds a level of depth;
  the usual natural source is a macro (`CollideMove16x32`);
- write `return` inside of the loop of an inline function instead of behind it (`DataUnpack`).

To lower a variable (fewer references or a longer life):

- write the expression at its uses instead of a named temporary;
- replace `T *p = &a[i]` by `a[i].f` at each use, or the other way round;
- change the place of the first assignment, for instance a constant before or after an `if`;
- change the order of independent groups of statements (`LiftDrawSides`).

Parameters:

- `addu tN,aN,zero` at the entry with later uses of `aN`: a local copy of the parameter that is
  used late in the function (`short xx = x;`).
- A `short` parameter has two pseudos, the incoming word and the variable. Assigning to the
  parameter keeps both alive and costs a copy. With a new variable for the result the incoming one
  dies early (`ObjectDrawStunStars`).
- A parameter that has a home in memory (on the stack, or spilled) counts its life twice. A copy,
  `T *p = data;`, does not. If a stack parameter lands in a register that is too low, drop the copy
  and give the parameter its real type (`SpriteDrawPinched`). If the original keeps a parameter in
  a register and the draft spills it, add the copy, after another statement (`SpriteSetLoad`).
- An odd choice of argument registers in the code before a call can mean that the call passes
  arguments that the callee does not use. Check its definition.
- A pointer parameter that is copied late (`u_short *p = (u_short *)addr;`) keeps its argument
  register busy during the first loads (`_spu_writeByIO`).

Values that cse shares by itself:

- Do not cache -1, a global or the address of a table row in a local: cse does it, and the local
  gets other references (`PracticeMoveSelection`).
- Two saved registers that look like pointer variables, `p = &stepX[quarter]`, can be the shared
  addresses of `stepX[quarter]` written plainly in two copies of the code (`RopeProbeLure`).

Conflicts and preferences:

- A register is avoided when another pseudo that conflicts prefers it. A copy from a value in `s0`
  is enough to keep others out of `s0`.
- A result computed with a value from local allocation prefers its register, and so do copies to
  argument registers.
- A variable cannot take `$a0` if it is live anywhere while `$a0` is set up for a call. One more
  use of the variable at a distant place can so change a loop (`PlayerUpdateRope`).
- A small block-local variable is placed before global allocation. A separate local for data bytes
  (`note` in `_SsGetSeqData`) takes its register first and moves the others.
- A value is tied to the register of its operand only if both live in one block. If the result of a
  step is in another register than expected, the variable is used in several blocks; try to assign
  the step to a variable that lives later in that register (`_SsVmSetSeqVol`: the volume chain uses
  the two pan variables).
- Variables of a block that is inside of an arm (`int t` in both arms of `_SsVmPBVoice`) are not
  the same as one variable of the function.
- cse uses the register in the chain of copies whose last use is latest in the function. Variables
  that several `case`s share have their last use in the last case; use variables of the block to
  control it.
- Moving a variable that is known to be 0: cse can take any register that holds 0 for the constant,
  for a shift count or a compare too. `reload_cse_regs` replaces `li x,0` by a copy from a register
  that holds 0 in the same or a wider mode. Two separate `addu x,zero,zero` mean that the first
  variable is narrower; a copy that nothing explains can be an assignment of 0 (`LoadLiftAdd`: a
  field that was just set to 0 is read).
- A value that cse1 cannot see as constant but cse2 can: a variable that is set to 0 twice, before
  and inside of an `if` (`LiftDrawFrontSprite`).
- The register that reload takes for spills is the one whose pseudos have the fewest references.
- `mflo` directly into a high saved register: the product had no name in the source; it stayed in
  LO and was loaded from there.
- A dead `if`/`else` counts until the last jump pass: its condition, the branch and the arms give
  references and life. Several variables that all lack one reference in a loop point to an earlier
  copy of the calculation whose result was overwritten (`_SsVmSetVol`).
- A value without a branch near it that is still not tied to its input: there was an `if` whose
  body was a dead store (`CardLoadReplay`).

## 12. Scheduling

Both passes work backwards through a block. The choice goes by priority (the length of the chain to
the end of the block), then by the class against the last chosen instruction, then by the later
position in the source. Statement order therefore only decides ties, but there are many.

- The first pass places an instruction that sets a new pseudo right before its first use, whatever
  its position, but only if this is the only assignment to the pseudo. A variable that is set twice
  stays in source order: `bit = 1; bit <<= n;`, or a sum in steps (`dma_execute`). The arithmetic
  of a `short` variable does not count as such an instruction either (`MapTestBox4`). Two loads
  that swap without a visible reason: one of the targets is a variable with several uses.
- A store through a pointer to a struct does not conflict with the load of a plain scalar at a
  fixed address, so the load can move above it. If the global is an array element or a field, it
  stays behind. Loads above the stores to local structs mean that the global is a scalar: two
  variables, not an array of two (`gExitPictureStripHeight`, `gExitCaptionLayerHeight` in
  `ExitPictureShow`).
- A byte store conflicts with every load. A `sb` before the reload of a global fixes the order;
  `sh` does not.
- Two `volatile` accesses keep their order. Give `volatile` only to the variables whose order the
  original keeps (`data_ready_callback`).
- With a `volatile` counter `for (...; i++)` reads it again after the store, `i += 1` does not
  (`SpuSetVoiceAttr`).
- The order of volatile loads in one expression is that of its evaluation. A temporary for each
  load mixes the address arithmetic differently (`_SpuSetAnyVoice`).
- A loop note is a barrier. If nothing in the original moves above a statement, it may be the end
  of a `do { } while (0)` macro.
- When more than 32 loads and stores are pending in a block, the next store depends on all of them.
  In blocks with 30 or more, one access more or less moves this point (`PlayerUpdateRope`).
- Stores of the fields of a primitive: the usual order is that of the PsyQ macros (`setXY0`,
  `setWH`, `setUVWH`: u0, v0, u1, v1, ...). `sb` with interleaved u and v against all u, then all v
  changes the position of constants.
- Many stores at the end after all the calculation: the values were in `short` locals.
- An access that is written before the byte stores is not merged with a later extension; written
  after them it is, and the scheduler moves it up again (`LiftDrawSpikes`: `lh; lhu` of the same
  global). In the same way a load into a `short` becomes a single `lh` only if no store follows it
  before its extension (`SpriteSetLoad`).
- A sum that is an argument of an inline function is placed next to its store. As a variable that
  is computed before the stores it stays early (`LureDraw`).
- `data = *p++; f(a, b, data);` and `f(a, b, *p++)` order the arguments differently
  (`_SsGetSeqData`).
- `(reg & 0xFF) | ((a | b) << 8)` on a hardware register: load the register in a statement of its
  own and make the operands of the shift `int`-sized to keep `lhu` first and `or` before `sll`
  (`SpuSetVoiceAttr`).
- The same index in several tables: the first table line emits the shared index. A copy of the
  index to another variable is emitted before the base address, the index itself after it
  (`SnailUpdate`).
- Two temporaries that are loaded in the wrong order: load them into named locals in the order of
  the original.

## 13. Stack frame

- Local arrays and structs are laid out in the order of their declaration, spilled variables in the
  order of their pseudos, that is of their declaration too. Move a declaration to swap two slots.
- A leaf function has no area for outgoing arguments: locals start at `sp + 0`.
- The size of a local array is the distance to the next object. A frame that differs by a multiple
  of 8 with the same code is an array of another size (`char tmp[32]` in `CdSearchFile`).
- An unused variable takes room as well (`GimmickInit`).
- Bytes behind a known struct that are never touched can belong to a larger struct that starts with
  it (`PlayerDraw`: a sprite entry that begins with a `RECT`).
- An empty slot of 4 or 8 bytes between the spilled variables is a left-over pseudo. When combine
  finds that an operand is always 0, it drops it but leaves a `use` of its register, which gets a
  stack slot and lengthens the life of everything around it. Sources: `(hit << 16) | flags` with a
  `hit` that stays 0 (`MapMoveBox4`), the division of a value that cannot be negative
  (`NameEntryDrawGlyph`), `n / 2` of an even number (`CardLoadReplay`).
- An extra spill can be an extra copy variable: `v = vy;`, used in one branch and changed in
  another.
- `lw s7,0x88(sp)` for a register parameter: it was spilled to its argument slot.

## 14. Inline functions and macros

- A repeated block of code is usually a `static inline` helper or a macro. Statement order inside
  of the helper changes the schedule at the call.
- Values that are not loaded again although a pointer store lies between are a sign of an inline
  function: its parameters are pseudos.
- Two copies of a `goto` end that count twice in the allocation can be a helper called twice
  (`ObjectUpdateAll`).
- A macro with `do { } while (0)` leaves loop notes: a barrier for the scheduler and one more level
  of weight. A `static inline` function does not.
- In an inline function a `return` inside of its loop counts with the depth of that loop.
- `return 1` in an inline function removes a jump that a `goto` keeps.
- A clamp that assigns the result to its parameter (`x = x < 0 ? 0 : ...`) needs no extra
  extension; a new `short` local does (`get_cs`).
- GCC 2.8.1 emits an `inline` function without `static` at the end of the object, GCC 2.7.2.3 emits
  it at its place. Both also inline it. The libraries use this (`set_alarm` in `libgpu/sys.c`,
  `cb_pause` in `libcd/cdread.c`).

## 15. The library compiler (GCC 2.7.2.3)

Most of the sections above hold for both compilers. The differences between the compiler of the SDK
and the GNU release are patches, explained in [LIBS.md](LIBS.md#3-compiler-patches). Specific to
library code:

- Everything is absolute (`-G0`); stores of scalars use `lui $at`.
- Built-in functions are on. `strcpy` of a string literal becomes a block move: `lh; lb; sh; sb`
  for `".."` if the destination is aligned (`CD_cachefile`).
- GNU as fills the last delay slot, as ASPSX did, also with the second half of a store to a global.
- In drafts with early returns try a nested `if`/`else` and `?:` as well. Three forms that matter:
  `return (busy && n == 0) ? 1 : n;` (`_sync`), nested
  `if (bit) { if (vol) ... else ... } else ...` (`SpuGetKeyStatus`), and
  `if (a & 1) { if (b & 1) goto ok; } return 0; ok: return 1;` (`_pad_intr_check`).
- A flag in a local, `fits = h <= 256; if (!fits) mode |= 0x24;`, gives a `slt` with a branch
  (`PutDispEnv`).
- An error block that an earlier test branches into is a `goto` into the block of a later `if`
  (`_SsVabOpenHeadWithMode`).
- A dead flag at the top of a loop that is tested in several cases explains an unused `sltiu` in an
  `s`-register: loop.c moved it out (`_SsContDataEntry`).
- Function pointers in tables (`_SsFCALL`) have `int`-sized parameters. With `short` a field of the
  table is loaded twice.
- Hardware registers: `volatile` pointers. reorg does not put their stores into a slot, the
  assembler may (`StUnSetRing`). A register per channel is
  `*(volatile u_long *)(0x1F801088 + (ch << 4))`, which gives `lui; addu; lw 0x1088` at each
  access. With `* 16` the sum goes to one register.
- A `while (cp < end)` with a `break` on the count inside of the body and a `for` with both
  conditions differ in the rotation of the loop and the place where the end pointer is computed
  (`CD_newmedia`, `CD_cachefile`).

## 16. Dead ends

- Do not search the cause of a register difference in the game compiler: it is the plain 2.8.1.
- Permuting statements does not find a missing reference or a duplicated end of a block. Read the
  allocation first. A permutation of independent stores is useful for the order inside of a block
  only.
- A tool that reports a match for code with junk (`p++; p--;`, conditions that are always true) has
  found what is missing, not the source. Work out which references or conflicts the junk adds.
- Some differences come from both compilers alike. Compiling a library function with GCC 2.8.1
  (`fdiff.py --cc1 tools/gcc-2.8.1/cc1`) helps only if 2.8.1 gets the detail right: then compare
  the sources of the pass.
