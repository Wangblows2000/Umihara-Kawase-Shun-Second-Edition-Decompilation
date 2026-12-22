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
  After the expansion's `mflo`/`mfhi`, maspsx adds a `nop` when the next
  instruction reads the result (ASPSX rule, checked on all 43 div sites).
  `mflo` after `mult` (GCC's own) never gets one.
- fdiff of a file still in `#ifdef NON_MATCHING` form tests the asm branch;
  test the C with `python3 tools/nmdiff.py src/<tu>.c <func>`.
- PsyQ names: see docs/psyq_symbols.txt (425 library functions).
- Helper: `tools/promote.py src/<tu>.c` re-tests NON_MATCHING blocks and
  promotes those that now match.

## Round 2-3 tricks (game, GCC 2.8.1)
- Register allocation: reuse one `short` local for unrelated values when the
  target shares a register. Do NOT use `register ... asm("reg")` pins,
  inline asm or fake prototypes: they are not how the original was written.
  Find the real source shape instead (types, real prototypes, variable
  reuse, statement order). Declaration order sometimes changes
  allocation (see Round 4); it always does change stack slot order (ascending) in big frames.
- Unused call arguments are a clue: pass the real (even unused) arguments.
- Repeated blocks are usually inlined `static inline` helpers; statement
  order inside the helper changes scheduling at the call site.
- Short locals stay HImode (sll/sra at each use, sh/lhu for spills); an int
  copy (`int jj = j;`) keeps a sign extension the target shows.
- Storing into a short field narrows the expression: compute into an int
  temp first to get `lh` + `andi` instead of `lhu`.
- `&A[i][j]` vs `(A[i] + j)->f` vs `*(p + i)` vs `p[i]` change addu operand
  order; `(T *)(i * 5 + (int)buf)` gives `addu idx, base`.
- `(short)(tbl[z] - 0xA0)` / `(short)(a + 1)` stop reassociation.
- `(char)(x >> 8) < 0` gives sll+bgez without CSE with `(short)x`.
- `default:` first in a switch puts its block first; a jump table needs
  >= 5 case labels.
- `do { if (a) { ...; break; } ... } while (0)` moves then-blocks out of a loop.
- Small extern scalars near each other: one extern each (else GCC shares a
  base register). A symbol read both absolutely and via $gp in one TU: read
  the absolute one through a neighbouring undefined extern array.
- Projection: `PRJX(x, z) = x * (z + 0x20) / 64 - (short)(gCameraXByDepth[z] - 0xA0)`
  (Y: gCameraYByDepth, 0x70). OT slot: `&gOrderingTables[gDrawBufferIndex].ot[n]`.
- fdiff prints an aligned diff count; in long functions the column count
  overstates the distance.

## Progress
`make progress` (ELF based; asm functions carry a `.NON_MATCHING` marker).

### Round 4 tricks
- A u16 temp feeding a u8 store (`v = t->u - 0x80; p->u0 = v;`) keeps the lhu, addiu and sb sequence. An inline `u - 0x80` gets folded into an lbu.
- To get an `andi 0xFFFF` wrap on every loop pass, use an `unsigned short` index variable.
- fdiff needs a scratch copy named exactly `code_XXXXXXXX.c` (any directory) to pick up the TU layout.
- Libraries: verify with `tools/checkc.py [--nm] src/lib/FILE.c`. The library profile is the default one (GCC 2.7.2.3 -O2 -G0). Do not add -fno-rerun-cse-after-loop.
- Loop-invariant hoisting is fragile in GCC 2.8: each re-move of an invariant doubles its insn_count and threshold drops by 3 per move. Inspect the decisions with `cc1 -dL`.
- When the target reloads constants or table addresses inside a loop, write the loop with a label and `if (...) goto top;`. `for`/`do` loops hoist them into s-registers.
- `if (!(c = expr))` tests expr's register and copies c in the delay slot.
- To stop cross-jumping of identical tails, give each path its own pseudo (`p[stride]` vs `p += stride`).
- Reusing one short for several roles can fix t-register assignment. Never fold a constant-only variable into a computed one.
- A short loop counter that shares a register with a value dying just before the loop: reuse that variable as the counter.
- Global `lh` + separate `lhu` + sext on return: write `X++; return X - 1;`. `return X++` gets CSE'd.
- Target loads before the store in an if/else join: compute an int temp in each arm, then store once after the if.
- Spill-slot order follows declaration order. Reorder the declarations to fix it.
- Declaration order of locals CAN change register allocation, not only stack slots (seen in LoopLiftAdd). Try permuting declarations.
- A parameter copy at entry (`addu $tN,$aN,$zero`) with later uses reading $aN means a short local copy of the parameter (`short xx; xx = x;`) is used late in the function.
- An if/else using `+=`/`-=` that ends in a common `sum += tbl[a & M]` cross-jumps into a shared tail.
- Combine turns `li -16; and` into `andi 0xFFF0` when the upper bits are known zero (after an lhu).
- Commutative operand order: combine puts SUBREG operands (short locals) ahead of plain REGs. To flip xor/and/add operands, change which operands are short.
- Caching `T *info = &arr[i]` changes global-alloc priorities. Writing `arr[i].f` at each use can fix an s-register swap.
- `sll x,16; srl x,31` comes from `(x << 16) < 0`. `(x >> 15) & 1` gives sra instead.
- A callee taking `unsigned char` makes the caller narrow the argument (`andi 0xFE`/`0xFF`). Check the prototypes in other TUs before adding masks.
- `cc1 -dg` (greg dump) lists the global-alloc order and conflicts.
- An unexplained argument-register choice can mean the call passes unused arguments. Check the callee's real prototype in other TUs before pinning registers.
- With a short `v`, `v = x - y` gets narrowed and loses y's sext. Write `x -= y; v = x;` instead.
- To build an address entirely in the result register, assign step by step into the result variable, with the other operand in an int temp computed first.
- A constant assigned to a reused variable at the end of every if/else branch makes the tails merge, and the constant load lands at the join.
- reorg predicts loop-exit branches as not taken. Wrapping `goto fail` checks in `do { } while (0)` makes the delay slots fill from the fall-through.
- A stack parameter loaded at entry instead of at its use is declared short/char.
- Identical calls at the end of both branches may be a cross-jump merge. Keep the duplicated source.
- GCC 2.8 global-alloc priority is `floor_log2(refs)*refs/live_length*10000`, and ties go to the lower pseudo number. Read refs and live length from the `-da` .lreg dump ("used N times across M insns") and aim for the ratio you need instead of permuting.
- A short local loaded from a `unsigned short[]` element gives an lhu, but combine does not learn the upper bits. That gives `li -16; and` and `srl` mixes.
- cse canonicalises `(plus constreg X)` to `(plus X constreg)`.
- If a call argument uses `sra` where you expect `srl`, the caller had no prototype in scope. Declare the callee without a parameter list (`void f();`).
- `if (v) v += (v >= 0) ? -1 : 1;` gives a single lh.
- loop.c moves an `if (c) { ...; goto X; }` block with no internal label to the first barrier of X's loop. Write duplicate blocks, not a shared label; cross-jumping merges them later.
- To stop loop rotation (the exit test copied before the loop), put a declaration at the start of the loop body.
- In cross-jumping, the copy that comes last in source order survives.
- `x == -1 || x == 0` folds to `(u16)(x+1) < 2`. Two separate ifs do not fold.
- If the target tests the copied register (`addu s0,v0; sll v0,s0,16`) after a call, the callee returns short. Make the callee's definition short too, so the prototypes agree.
- Reusing a parameter variable as a temp makes it non-local, which stops local-alloc from tying registers.
- An int temp built in steps (`t = a; t *= b;`) keeps the product's register choice free.
- Call arguments not narrowed to short mean the callee was K&R-defined or unprototyped at the call.
- Reorg's backward delay-slot search stops at code labels.
- A `lui v0; lh v1,%lo(gCameraCenterX)(v0)` load with a mismatched base register is a table element (`gCameraXByDepth[0x20]`). Camera positions are element 0x20 of the projection tables.
- A two-case `beq/beq/j default` chain is a switch.
- Ending each branch with its own `v = 0;` (merged by cross-jumping) raises v's global-alloc priority.
- `(i + 6) << 8` keeps the sll/sra/addiu order, where `(i << 8) + 0x600` gets reassociated.
- `s = bx = px & 7` gives a copy register. `for (i = hit = 0; ...)` copies i from hit.
- Libraries: maspsx emits no label-nop for lib code. Library ASPSX leaves the load-delay nop before the label.
- gp-relative access needs tentative definitions (`u8 D_x[8];`). Declaring the symbol `extern` gives absolute addressing.
- To avoid a base-pointer register the target does not use, write the fields directly off the main struct.
- `if (c ? A : B)` gives a beqz/j layout.
- To keep a volatile store out of a jalr delay slot (and to get a base-register pseudo), store through a computed pointer: `*(volatile int *)(p + 8) = 0;`.
- set_preference also counts `dest = op(src, ...)`. A local-alloc'd consumer's hard register becomes a preference of the global pseudo, and that pushes its neighbours around through regs_someone_prefers.
- Computing a value (e.g. `q = p + 1;`) just before a test lets reorg fill that test's delay slot with it.

## Game compiler is stock GCC 2.8.1 (measured)
Tested against all 485 matched game functions and the 45 game drafts:
- GCC 2.8.0
- flags -fno-schedule-insns(2), -fno-rerun-cse-after-loop and -fno-strength-reduce
- changes to the sched alias rules, global/local-alloc priority formulas and rank_for_schedule

Every variant either changed nothing or broke existing matches. The remaining drafts are source-shape problems.
`GAME_CC1=path` (tools/buildcfg.py) overrides the game cc1 for experiments.

## Permuter notes
- decomp-permuter ignores branch targets by default and can report score 0 for wrong code. Run with `--no-ignore-branch-targets` and always confirm with nmdiff.
- Reject matches that need junk (reusing a loop counter as a temp, shared zero temps). Keep the finding in the draft comment.
- Matches found: statement reorder before a store (PlayerKnockOut), hoisting a `short` temp ahead of a test (PegRowAdd), `int` parameter narrowed only at its use (PistonDrawCap).

### Round 5 tricks
- `lh` + `srl 15` + `andi 1` next to a separate `lhu` of the same halfword (flag in bit 15, value in bits 0-14): write `(s->f & 0x8000) != 0` and `s->f & 0x7FFF` on a plain `short` field. Bitfields give `lw`/`lhu`/`lbu`, and `>> 15` forms get CSE'd into one load (GimmickLoadSprites).
- cse's fold_rtx swaps a commutative `(plus base idx)` to `(plus idx base)` when `base` has a constant value it knows, such as a symbol address. A target `addu rd, base, idx` with base first means cse did not know the base was constant at that point.
- A short parameter has two pseudos: the incoming SI copy and the HI variable. cse rewrites a paradoxical `(subreg:SI b)` back to the SI copy, which keeps that copy alive. It then conflicts with `b`, and `b` moves off its argument register (an extra `addu a3,a2` at entry). Seen in ObjectDrawStunStars, and not solved there.
- GCC 2.8 counts each REG_N_REFS reference as loop_depth, so a reference inside a loop counts 2. When you compare global-alloc priorities from the .lreg dump, the "used N times" figure already includes this weight.

### Round 5 tricks
- An `unsigned short` local assigned from an int-returning call is a plain `move` (no andi), and that copy is scheduled after the next call's argument setup (`a0 = 0; jal; move s0,v0` in the delay slot). An `int` local's copy stays right after the call. `(short)ret` casts still give sll/sra. With a u16 local, `(short)ret == 0` folds to andi 0xFFFF and `(short)ret != 1` keeps sll/sra (main).
- If the target calls with a temporary base (`lui s0; addiu s0`) and later copies it (`addu s3,s0`) into a loop pointer, use the global directly in the early calls and write `p = D_X;` just before the loop. CSE turns that assignment into a copy of the live base. An `ot = D_X` that is also used by the early calls gets its own register instead.
- reorg fills an empty `jal` delay slot by scanning forward, also past other calls, so a constant load or copy can show up many calls before its source position. Watch for this when an `li sN` appears very early.
- sched/alias (gcc 2.8 `true_dependence`): a QImode store always conflicts with a scalar load. A non-QI store to a struct at a varying address does not. A `sb` before a global reload therefore orders the reload, and `sh` stores do not.
- global.c `find_reg` pass 0 skips hard regs that a conflicting lower-priority allocno prefers (`regs_someone_prefers`) unless this allocno prefers them too. A copy from a local-allocated pseudo (`ot = tmp` with tmp in s0) is enough to push another global off s0.
- decomp-permuter crashes (KeyError in perm_temp_for_expr) on calls to implicitly declared functions. Add `int f();` declarations to base.c, which keeps the same codegen.

### Library cc1: two more GCC 2.8 backports (tools/patches)
- cse-notregcost: 2.8 notreg_cost, so a lowpart truncating SUBREG of a pseudo costs like a register in cse. Without it, short/char parameters get a second register (the HImode/QImode param pseudo is kept apart from the incoming SImode pseudo: `addu t1,a2` copies on entry, `move v1,a0` before an sb). 13 lib drafts matched with it, 0 regressions.
- reorg-ujump: 2.8 fill_simple_delay_slots also fills an unconditional jump from its target. Signs that you need it: a conditional branch slot stolen from a following `j` (steal_delay_list_from_fallthrough), a `j` whose slot holds the 2nd insn of the target block, a `j join` filled before the earlier branch to the else block.
- When a lib near-miss is about which register or which delay-slot insn, compile it with tools/gcc-2.8.1/cc1 and the lib flags. If 2.8.1 gets it right, diff the pass in /home/user/gcc and backport. Rebuild with `GCC_WORK=<scratch> sh tools/build_gcc.sh 2.7.2`, then run `LIB_CC1=<new cc1> tools/checkc.py --nm src/lib/*.c` to check every match.

### Library cc1: make_extraction backport (tools/patches/gcc-2.7.2.3-combine-extraction.patch)
`(short_x & 0xFF00) >> 8` where the sign-extended `short_x` is also used later: stock 2.7.2 combine
merges sext+and+shift into `srl v,(x<<16),24` sharing the `sll`; the target (and 2.8.1) keeps
`sll; sra; andi 0xff00; sra 8`. Cause: 2.8.1's `make_extraction` (may return 0, uses
`wanted_inner_reg_mode`). The patch backports it plus the null checks in its callers
(find_split_point, make_field_assignment). Found by stepping both cc1s in gdb with
`break recog_for_combine if insn->fld[0].rtint == UID` + `call (void)debug_rtx(*pnewpat)`
(rebuild combine.o with -O0 -g in a scratch GCC_WORK tree first).

### Lib round (libcd/libspu/libetc/libgpu drafts)
- Volatile hardware-register pointers (`extern volatile u_char *D_X;`): reorg will not put a volatile store in a `jal` delay slot. The assembler fills the slot instead and keeps the load-delay `nop` (StUnSetRing StUnSetRing).
- Two `volatile int` globals keep their stores in source order through sched. Make only the stores the target keeps ordered volatile (data_ready_callback).
- `(base->arr + i)->f` vs `base->arr[i].f`: the first form computes `i*16` before the base load. That changes the addu operand order and the branch layout after an `if (i == -1)` (SpuGetKeyStatus SpuGetKeyStatus, found with the permuter).
- `*I_STAT & *I_MASK` on u_short registers: combine swaps the `and` operands when it merges the two zero_extends. Read one into a `u_short` local first (`stat = *I_STAT; if (*I_MASK & stat)`) (trapIntr trapIntr).
- Undefining HAVE_conditional_move in jump.c (BRANCH_COST 1 then skips the scc block) breaks 10 lib matches, so it is not the cause of the leftover `move v1,v0; bnez v1; li v0,0` tails.
- That tail is the 2.8 jump.c transform `if (c) { x = a; goto l; } x = b;` -> `x = a; if (c) goto l; x = b;`. Backported to 2.7 it matches CdReset and _SsReadDeltaValue but breaks _sync and SpuGetKeyStatus, so it is not applied. Script: q9/mkpatch.py in the round's scratchpad.
- An extra `lbu` reload of a byte just stored (`*p = level; if (*p) printf(.., *p, ..)`, where the target reloads `*p` for the argument but tests `andi level,0xff`) is a compiler difference. 2.7.2 forces a MEM operand into a QImode reg before zero/sign_extend (`-fforce-mem` in optabs.c emit_unop_insn and in expr.c NOP_EXPR). cse then sees that reg equals the stored subreg and drops the reload. 2.8 extends straight from memory. Backporting both spots matched SetGraphDebug with 0 regressions over src/lib.
- A permuter score of 0 on a branchy `return 0/1` function is often junk (`p++; p--;`, dead `if (p || X)` wrappers that only stop the scc fold). Reject these.

### Round 6 tricks (agent r6c)
- `(u16)cx < D_X` with a u16 global is shortened to an HImode compare, so D_X is loaded as an HI reg. A later int `y * D_X` then zero-extends that reg with `andi 0xFFFF` before the mult. If the target multiplies the lhu register directly, make the index arithmetic 16-bit: `u16 idx = cx + (u16)cy * D_X;` (the narrowed multiply uses the HI reg as is), and a `u16 w = D_X;` assigned after it becomes a plain `move` (ObjectFindSpawnSpot).
- A sweep over adjacent statement swaps and local type toggles (scratchpad r6c/sweep.py + gen_mut.py) is a cheap first pass, but on pure regalloc drafts it rarely moves the score.
- An s-register swap between a temp and another local: replace the temp with its expression at its only uses (`(ny2 >> 8)` instead of `y2 = ny2 >> 8`). That changes refs and live length and can fix the swap. Making a coordinate local `short` instead of `int` fixed another s0/s1 swap (CollideMove12x12, 43 to 12).
- If a target reloads a global inside an if-block where ours reuses an earlier load (an extra lhu next to an lh), compile with cc1 `-fno-cse-skip-blocks` and `-fno-cse-follow-jumps` to see which cse path extension merges the loads. Only the source structure can change that, not the cast (CollideMove12x12, unsolved).

### Round 6 tricks
- A goto-built loop (`goto test; loop: ... test: if (*s) goto loop;`) and the matching `for (; *s != 0; s++, x += w)` give the same code but different register allocation. When a sibling function with the same body already matches, copy its loop syntax exactly (TitleDrawText matched with MenuDrawText's for loop).
- A rotated loop whose first test compares against an unrelated register that is known to be 0 (here r after `if (r != 0) return`) and whose counter is a copy of the sum register: write `for (i = sum = 0; ...)`. cse picks those registers for the constant 0 (CardLoadReplay).
- Moving a constant assignment (`flag = 1;`) before an if instead of after it can swap two s-registers (global-alloc live length), but cse may then use that register as a shift count (`sllv`) for a later `* 2`.
- Statement order of independent projections (nl/nr before nt/nb) changes global-alloc live lengths; a scripted sweep over group orders fixed an s0/s1 swap (LiftDrawSides). PsyQ setUV4 order (u0, v0, u1, v1, ...) instead of all v then all u fixed a schedule there too.
- Scratchpad tools from this round: r6/sweep.py (parallel fdiff over generated variants; GEN.py yields (label, body) for the NON_MATCHING body) and r6/tv.py (old/new replacement lists, nmdiff each).

### Round 6 lib-compiler tricks (agent r6 lib)
- The 2.8 jump.c "gotoset" transform is now applied (tools/patches/gcc-2.7.2.3-jump-gotoset.patch, plain 2.8.1). The two lib functions it broke matched again after a natural source rewrite: _sync now ends with a single `return (... && n == 0) ? 1 : n;`, and SpuGetKeyStatus uses nested `if (bit) { if (vol) return 1; else return 3; } else ...`. With gotoset in, early-return chains and ternaries give different code, so try both when a draft ends in `li v0,1 / li v0,0` tails.
- 2.8.1 jump.c only does the store-flag (scc) fold for `x = c ? 0 : K` when K is a power of two. Backport: gcc-2.7.2.3-jump-storeflag.patch.
- If the lreg RTL is the same but local-alloc picks a different register for a function-pointer or callee pseudo, look at the call patterns. 2.8.1 mips.md matches the call address as an operand (`call_insn_operand` "ri"), which gives qty_phys_sugg a v0 hint (gcc-2.7.2.3-mips-calladdr.patch; checkRECT). After a PREDICATE_CODES change, delete the build dir's gen*.o, gen* and s-* stamps so genrecog is rebuilt.
- Clamp helpers (`cx = x < 0 ? 0 : ...; return ... | (cx & 0x3FF);`): assigning the clamped value back to the parameter (`x = (x < 0) ? 0 : ...;`) instead of a new short local removes the extra sign-extend pair (permuter, get_cs/800541DC).
- printf-style `func(char *fmt, ...)` whose target stores a0-a3 inside the body (a2/a3 through a base register sp+0x1C) and reloads fmt: no 2.7.2 or 2.8.1 varargs form found (K&R `va_alist`, a struct argument and explicit int parameters all fail; printf).
- A frame size that differs by a multiple of 8 with otherwise identical code usually means a local array of a different size. The target's `addiu sp` and the stack offsets of the other locals give the size (CdSearchFile CdSearchFile: `char tmp[32]`, not 16).
- If the target derives one global table's address from another (`lui/addiu v1,&A; addiu v0,v1,0x100` for `B[i]`), the original has one symbol, so cse's related-value code can link the addresses. Declare the adjacent tables as one 2-D array (`extern int CD_com_table[4][32];` for the four libcd command tables, used as `CD_com_table[3][com]`) and the separate data labels still link at the same addresses (CdControl CD_cw).
- Loop rotation and SR: a target that recomputes `base + i` on every pass while ours walks a pointer shows a strength-reduction difference. The loop-givbenefit patch covers the common case. To check, compare `-dL` dumps (`giv ... combined with`, `not worth while`) from our cc1 and from a 2.8.1 build.
- `for (...; cp < end && i < 64; i++)` and `while (cp < buf + 2048) { ...; if (++i >= 64) break; }` differ in loop rotation and in where the end pointer is computed. The second form matched CD_newmedia and cut CD_cachefile from 33 to 12 diffs. The 2.8 store order (parent before id) also counted.
- An argument computed into a short local before the other loads (`short n = sep_no | (seq_no << 8);`), and `pan & 0xFF` instead of `(u_char)pan` for a char passed as a stack argument, fixed the schedule of _SsContPanpot.
- `(CD_dir + dir - 1)->pos` folds to `dir*44 + (base-44)`. `CD_dir[dir - 1].pos` multiplies `(dir-1)*44` (CD_cachefile).
- Tried and rejected: the 2.8.1 reload_cse_regs pass (reload1.c + toplev.c). In full it breaks 36 lib matches (it replaces constants with registers that hold them, e.g. `addu a0,a0,a1` for `+1`). Limited to MEM operands in simplify_operands it gives 0 regressions but only cd_read_retry 23 -> 22 and _SsVmSetSeqVol 95 -> 99, so it was not adopted.

### Round 7 lib tricks (agent r7 lib)
- Lib flags no longer use -fno-builtin. 2.7.2 expands `strcpy(dst, "..")` with a constant string into a block move: 2 bytes as lhu/sh, 3 bytes as lh+lb / sh+sb when the destination alignment is known. A target with such moves plus no strcpy call wants the literal in the source, and the .rodata string symbols then come from the C file (CD_cachefile CD_cachefile).
- `if (a & 1) { if (b & 1) goto ok; } return 0; ok: return 1;` gives a v0/v1 order that `return (a & 1) && (b & 1);` and its if/else forms do not (_pad_intr_check).
- A loop whose exit test and return sit inside the loop body (`while (1) { ...; if (cond) { cleanup; return ret; } }`) lets loop.c share a hoisted invariant address register with the exit code. With the return after the loop, the address is rebuilt with a fresh lui (CdReadSync CdReadSync).
- PutDispEnv: a store-flag local (`fits = h <= (pal ? 288 : 256); if (!fits) mode |= 0x24;`) and an `x ? (d * x) >> 8 : d` expression inside the sum, in place of an if that reassigns d, fixed both the branch shape and the operand order.
- Tried and rejected: the 2.8.1 local-alloc update_equiv_regs change that moves a single-use init insn to just before its use when outside a loop. It caused 0 regressions and fixed nothing: only dma_execute changed (100 -> 96 insns).
- The permuter queue trick `while pgrep -f "permuter.py X"; do sleep; done; ...` never ends, because pgrep -f matches the waiting shell's own command line. Use `pgrep -f "[p]ermuter.py X"` or wait on a PID.

- Large-draft triage: diff opcodes with registers and branch targets stripped (difflib over mnemonic+imm) to separate structure diffs from regalloc noise; fix those first.
- A target `addu sN,vX` copy right after a few conditional ORs into vX (then more ORs into sN) means the source built the first part in a separate variable and assigned it (PlayerUpdate pad bits).
- Unextended short temps: if target computes `k + 1` without sll/sra before passing to a short param, the result var is short (e.g. `short ny = k + 1`), not int.
- Sweeping "merge var u into v" over same-type shorts can cut regalloc diffs a lot (PlayerUpdateRope: held->x, aligned 1115->609), but keep only merges that read naturally.

### Round 6 tricks (LiftDrawSpikes)
- Target `lh rF; lhu rN` of the same global with no `sll/sra` and the sext hoisted out of a loop: declare the far local `short`, assign the loads AFTER all byte stores into the prim (`p.u0..`, `p.v0..`). combine merges `lhu`+hoisted sext into `lh` only when no memory store sits between them (combine's mem_last_set). sched1 then moves the loads back above the `sb`s.
- `setUV4`-style interleaved byte stores (`u0,v0,u1,v1,...`) changed the sched2 order of the `sb`s vs a constant `li`.
- `for (xx = x, i = 0; ...)` instead of `for (i = 0, xx = x; ...)`: the counter then reuses the dying parameter's s-register.
- A temp computed before an `if` (rather than as the first statement inside it) lets reorg put it in the `if` branch's delay slot.

### Round 7 tricks (PegDrawCap)
- A signed `/1024` whose dividend stays live afterwards gets the "copy in delay slot" form (`bgez t0; addu t1,t0`). If the dividend dies, the form is "in place" (`bgez t0; nop; addiu t0,t0,0x3FF`). If the target shows the copy form and the quotient is reused, write the expression `c * 10 / 1024` again at each use instead of keeping a temp. CSE shares the product, so the product stays live.
- Six vertex stores grouped after all the projection maths (and an unexplained reload of a callee-saved register) mean the original computed the values into short locals and stored them at the end.
- `e = &table[idx]; ... e->clut` instead of repeating `table[idx].clut` puts the idx*16 shift ahead of the `lui/addiu` table base.

### Round 7 tricks (PistonDrawBody)
- Constants assigned in both arms of an if (`ub = 0x60; vb = 0;` / `ub = 0; vb = 0;`) keep vb as a pseudo with a stack slot. One `vb = 0;` after the if gets constant-folded instead. Cross-jumping merges the two `vb = 0` stores into the join block.
- Spill-slot offsets follow pseudo creation order, which is declaration order. If the target's slots are out of order, move that local's declaration first.
- Read branch polarity from the target. `bltz → else-arm at the end` means the source is `if (v >= 0) {...} else {...}`. The flipped polarity also changed loop.c's hoisting of the sign math.
- `a = b = X` stores b first. Use separate statements when the target stores in reading order.
- A setUVWH-style block that writes `ub + u` and `ub + u + 0xB` at each use, instead of `u = ub + u` first, gives the `addu v1,ub,u` operand order and the u0/u2-then-u1/u3 schedule.
- Keep a computed shade in its own local (`col = s / 8 + 0x40`) instead of overwriting `s`. That gives the separate-quotient division form.
- Load two table values into named locals (`nx = T[a-0xE0]; ny = -T[a+0x20];`) to get the address-computation order.

### Round 7 tricks (WaterDraw)
- expand_end_loop (stmt.c) rotates a loop whose body starts with an exit test (`if (!room) break;`). The test moves to the bottom and jump.c copies it in front of the loop. `do { if (room) { body } else break; } while (c);` keeps the test at the top without rotation, because the first conditional jump targets the else-label, not the loop exit. Unlike the block-declaration trick, this does not change register pressure.
- Two things together put a value in a spilled SImode word that the target stores with `sw` and reloads with `lhu`. First, write the short-narrowed expression at each use (`p->y0 = ybot + dh`) in a real loop. Second, use the plain variable instead of a `u8 uw = w` copy, so loop.c hoists the add before the w/h copies.

### Round 7 tricks (PlayerUpdateRope / PlayerUpdate / CollideMove16x32)
- loop.c hoists an invariant only if threshold*savings*life >= insn_count (see the -dL dump: "moved to" or "not desirable"). Writing `*(T + i)` instead of `T[i]` changes the RTL order of the address and index, so the `lui/addiu` life changes. That decides whether the table base is hoisted out of the loop.
- If the target has no `sll/sra` after a `jal` to a function that returns short, the TU prototype returned `int`. A `short` return type makes the caller re-extend the value.
- Brute-force short independent statement runs (5-7 statements, with ordering constraints). One permutation matched a whole 50-insn tail where hand edits did not.
- Callee-saved registers go to pseudos in priority order, lowest free register first. If one region of a variable is in a different register from the rest, rename only that region to another existing variable (a scripted sweep over regions x variables). The original often reused a variable there.
- A loop counter and a later temp in the same register (for example a1) usually mean one variable in the original. Merging `at`/`step`/`i` took 186E0 from 121 to 80 differing insns.
- `if (c < 4) { n++; } else { if (c < 8) n++; x = d & 0xF; }` (assignment after the inner if) stops jump2 from cross-jumping the two `n++` tails.
- Leaf functions have no outgoing-argument area, so locals start at sp+0 and spill slots follow them. Read local array sizes from the gap between the last array access and the first spill slot.

### Round 8 tricks (LiftDrawFrontWall / ExitPictureShow / WaterDraw)
- `short / const` is *shortened* by c-typeck (HImode division), so `tx / 96`
  used in an int expression gets `sll/sra 16`. If the target uses the raw
  quotient, cast the whole factor: `n = (short)(a / 96 - b / 96 + 1) * (short)(...)`
  narrows the minus/plus/mult to HImode and smul widens with no extension.
  Likewise write remainders as `tx % 96` (not `tx - tx / 96 * 96`).
- A hoisted `negu sN, scroll` before a loop with `addu` inside comes from
  `-scroll + tbl[j]` (the negation is a loop invariant); `tbl[j] - scroll`
  gives a plain `subu`.
- Pad edge detect with `lw v1; nor v0,zero,sP; addu sP,v1` is
  `pad = D; if (pad & ~prev & mask) break; ... prev = pad;` at the loop end.
- CSE head choice for a copy `x = sx`: x becomes canonical only if its last
  reference (function-wide stream order) is after sx's. Variables shared by
  several switch cases get their last reference in the last case, so declare
  case-local copies (`case 1: { short xx; ... }`) to control which register
  the first wrap test reads. Reordering `x = nx; sx += w;` at the loop end
  also flips it.
- Target has the same copy in the loop-entry branch delay slot and in the
  latch delay slot: write the copy as the first statement of the do-while
  (`do { prev = cur; cur = f(); ... }`), not before the loop and at its end.
- loop.c: every already-moved invariant doubles insn_count for the rest of
  that loop, and each move lowers threshold by 3. This decides whether a
  constant address is hoisted out of one loop level or both.
- _SsVabOpenHeadWithMode matched. (1) The target's `vabid < 16` test branches straight to the shared error block, not to the later `vab_id >= 16` test: `} else goto fail; if (vab_id >= 16) { fail: unlock(0); return -1; }`. (2) An a1/a2 swap was a global-alloc priority tie (global.c allocno_compare: `floor_log2(refs) * refs / live_length * 10000`; both were 2*4/16 = 1*3/6 = 0.5, so the lower pseudo number won). A local `u_long form = hdr->form;` gave the load an earlier pseudo and fixed it. The permuter found this as `new_var`.
- With a volatile loop counter, `for (...; i++)` re-reads i after the store, but `i += 1` does not (SpuSetVoiceAttr tail).
- In SpuSetVoiceAttr, `(RAW & 0xFF) | (rate << 8) | (mode << 8)` keeps the RAW lhu first. `((rate | mode) << 8)` lets sched hoist the `or` above the load. Neither gives the target's `or` then `sll`, so 12 insns still differ.

### Round 9 notes (dead ends, to save the next attempt time)
- WaterDraw: the last `sb ..0x25` uses the a1 arg copy in the original
  because sched1 put `a1 = p` before the last store (local-alloc's
  optimize_reg_copy_1 then rewrote the store). Reordering the UV stores,
  setUVWH-style comma statements and moving `x = nx; sx += w;` did not change it.
- ExitPictureShow: wrapping dm/sp/dm2/sp2 in one local struct folds the
  0x60/0x130 offsets into the store displacements (the target keeps a separate
  `addiu 0x60` / `addiu 0x130`), so the arrays were separate locals.
- LoadLiftAdd: the original's dead `addu t6,t0,zero` is not caused by the
  inline helper's `n` initialisation (`short n = 0;`, `n = 0; for (;...)`).
- cd_read_retry (CdRead2 retry) matched with `return CD_read.rcnt = -1;` in the two inner error exits, in place of `rcnt = -1; return rcnt;`. The assignment-expression form changes the RTL enough that jump2 cross-jumps those two sites together, not site 1 with site 2. Try it whenever the target merges a different pair of identical error tails.
- A loaded temp (`lhu a0` followed by `andi v0,a0,...`) that is not tied to its result register by local-alloc is a sign of a user variable used in more than one block. combine_regs refuses pseudos with `reg_qty < 0`, meaning not local or dying more than once. _spu_writeByIO got closer with one `u_short cnt` reused for both `spucnt` read-modify-writes (13 -> 12 aligned).
- _spu_pitch2note: `long fine` (no sign extension, because the sum is truncated anyway), `f++; f += fine;` with `long f`, and `(u_short)f` at both uses gets within 6 insns. The target still keeps `f + 1` in a fresh register and shares one zero extension. `fine + (f + 1)` gets reassociated by fold.
- WaitEvent split: the .s now holds only the 16-byte B(0x0A) stub and `_SpuIsInAllocateArea` (_SpuIsInAllocateArea) is C. funcs.txt and asm_templates.txt were regenerated with `tools/asm_pack.py pack`, and `make` prints OK.
- _spu_note2pitch (note2pitch): `fine %= 128;` in place of `fine &= 0x7F;` (u_short fine) took the draft from 34 to 8 aligned insns. The two forms reach cse differently, and the modulo form shares the zero extension of fine the way the target does. Try `%= 2^n` whenever a masked u_short gets a second `andi` or the wrong register.
- _spu_note2pitch: the permuter matches it (0) only by wrapping the `if (idx < 0)` body in `do { ... } while (0)`. The loop notes make flow.c weight idx's refs by loop depth, which raises its global-alloc priority above q (ns/12). That is not natural C, so the draft stays at 8. If the original was a macro, that is the explanation.
- _SsVmPBVoice: `int t` declared inside each pb branch (two block-local temps) in place of one function-scope t took it from 26 to 13. A user variable shared by both branches is global-alloc'd and gets the pb register. The rest is sched1 load order and reorg keeping the else-branch tone zero extension.
- _SsVmDoAllocate: the target reaches _svm_cur.voice as 2(&vag) after the vag if/else. That means cse still had the &vag register at the voice read, so the read was inside each branch. Putting `_svm_sreg_dirty[voice] |= 8;` in both branches (jump2 cross-jumps the identical tails afterwards) took it from 32 to 21. Rule: an access after an if/else that uses a base register from inside the branches points to a duplicated statement that jump2 merged.
- _spu_writeByIO: the stat zero extension in a1 (not a0) and the size-first parameter copy survive stat/size/addr type sweeps, statement order and declaration order. _spu_t: if/else or ternary forms of chcr and an addr temp for va_arg do not move the 0x1000201 `ori` into the bne delay slot.

### Allocation and scheduling diagnostic (tools/gccdbg.py)

For register-allocation and scheduling ties, read the compiler's own decisions
instead of sweeping variants blind.

- Build once: `sh tools/build_gcc.sh dbg` builds GCC 2.8.1 in a separate tree
  (`build/gcc/dbg/`) with `tools/gccdbg_patch.py` applied and puts the cc1 in
  `build/gcc/bdbg/cc1`. The game cc1 in `tools/gcc-2.8.1/` is not touched.
  Library: `sh tools/build_gcc.sh dbg272` builds GCC 2.7.2.3 with tools/patches
  and the same instrumentation into `build/gcc/bdbg272/cc1`
  (`tools/gcc-2.7.2/cc1` is not touched). gccdbg.py uses it, with the library
  flags, for any src/lib/ file. It writes the same .s as the stock lib cc1 on
  all src/lib/*.c, with and without NON_MATCHING. Printed priorities follow
  2.7.2's allocno_compare (`.../live*10000*size`).
  The patch only adds `fprintf(stderr)` calls that run when `$GCCDBG` is set,
  so the debug cc1 writes the same .s as the stock cc1 (checked on every
  code_8003*.c TU).
- Run `python3 tools/gccdbg.py src/code_X.c func_X [gls]`. It compiles the
  function's NON_MATCHING candidate (like nmdiff.py) and prints for that
  function only:
  - `g`: the global-alloc order, one line per allocno: pseudo, refs (weighted
    by loop depth), live length, calls crossed, priority
    `floor_log2(refs)*refs/live*10000`, and the hard reg it got. Ties in
    priority go to the lower pseudo number.
  - `l`: the local-alloc order for each basic block: qty, pseudos, refs,
    birth/death, suggested-reg counts, priority, and the hard reg.
  - `s`: every sched1/sched2 pick: `SCHED1 fn bN T-k pick UID | ready:
    uid(pPRIO cCLASS lLUID) ...`, with the ready list in rank order. The
    scheduler works backwards from the block end, so an insn picked earlier
    ends up later in the code. The order is by priority, then by class
    against the last scheduled insn, then by higher LUID (later original
    position). `p2130706433` is LAUNCH_PRIORITY: sched1 gives it to insns
    that set a new pseudo, so those are placed just before their first use.
  The cse/combine/lreg/greg/sched/sched2 RTL dumps go to
  `build/gccdbg/func_X/x.i.*`. Their insn and pseudo numbers match the
  printout.
- How to use it: find the pseudo or insn that loses the tie (one grep on
  the printout), work out what has to change (one more ref, one less live
  insn, a later LUID, the insn not being ready at that cycle), and pick a
  source change that does that. Each variant takes one compile to check.
  Scratch helpers:
  `/tmp/claude-0/s/384386846328/scratchpad/{batch,gq,vrep,sweep}.py` apply
  replacement lists and print the gccdbg lines plus the nmdiff count.
- WaterDraw (matched): the last `sb ..0x25` needed the a1 arg copy
  `a1 = p` placed before it in sched1, so that optimize_reg_copy_1 rewrites
  the store to a1. The trace showed that at the load-delay cycle the ready
  list was `491(p2 l71) 467(p2 l58)`, with 491 = `a1 = p` and 467 =
  `x = nx`. The two were tied and 491 won on LUID. Moving `x = nx;` (and
  `sx += w;`) after the AddPrim call gives 467 the higher LUID, so it fills
  that slot and the a1 copy goes before the store. The case 1 wrap test read
  xx where the target reads sx: cse's canonical register for a copy chain is
  the member whose REGNO_LAST_UID is latest. A `sx += w;` in case 1's loop,
  like the one in case 0, keeps sx alive longest. loop.c then deletes it as
  a dead biv, so it adds no code.
- ObjectDrawStunStars (matched): `g` showed the HI var b and the incoming SI param
  pseudo always conflicted (b in a3, extra `addu a3,a2`), whatever the
  negate spelling. cse rewrites every read of b into the param pseudo, so
  assigning to b keeps both alive. A separate clamped variable r (`if (b < 0)
  { r = -(b << 1); if (r >= 0x18) r = 0x18; } else { r = b; if (r >= 0x18)
  r = 0x18; }`) lets the param pseudo die early, and r gets a2.
- FloorPistonDraw: `g` gives y (r159, refs 12, live 28, pri 12857) against c
  (r189, refs 6, live 9, pri 13333) for s0 with the target schedule
  (`y + h + 0xF > gCameraY`). To match, y needs live <= 27 (a tie that y
  wins on pseudo number), or c needs live >= 10, or y needs a 7th ref. The
  copies `a0 = x; a1 = y; a2 = c` before PistonDrawCap are p1 ties kept in
  RTL order, and y's live range ends at the a1 copy. Expression forms of
  the condition, c and the call args do not change those numbers.
- NameEntryDrawWithMovie: `s` shows that in sched2 the F364 reload (insn 201) ties
  with the h store (177) at p5, and the h store wins on LUID. The target
  needs sched1 to emit `h value, sb u0, h store, reload`. sched1 issues the
  reload (LAUNCH) as soon as its load latency allows, which is right after
  the sb. All 720 orders of the six SPRT field stores were tried, and the
  best is 6.
- PegDrawBody (matched): the x add has to be placed after the next table
  address and before sc0's +0x3C0. This is a tie on LUID among
  LAUNCH-priority insns, so the fix is statement order: `x0 = x + dx0;`
  goes between the dx1 and sc1 lines, and `x1 = x + dx1;` goes after sc1.
  Write `x + dx0`, not `dx0 + x`: expand_binop swaps a commutative op whose
  target is op1, which gives the wrong addu operand order.
- ObjectDrawUnmirrored (matched): the target splits the gPlayerCatchProgress address
  (`lui` into its own register, then `lhu 0(reg)`). A small scalar extern
  under -msplit-addresses stays one unsplit `(mem symbol)`. Declaring it
  `extern unsigned short gPlayerCatchProgress[];` and reading `gPlayerCatchProgress[0]` splits
  the address. A `short s = (short)gPlayerCatchProgress[0] >> 5;` temp before the
  call puts the load where the target has it.
- SnailUpdate (matched): the target emits each table base (`lui/addiu`)
  before the index copy or sign extension. That is the order you get when
  the index is the short var itself (`kSnailCrawlVelocity[d]`), because the int
  extension of d is then emitted inside the index expression, after the
  base. A separate `int a = r;` copy is emitted before the base and loses
  the LUID tie. Set `d = o->unk2C & 7;` directly: combine then reduces
  (int)d to a plain copy of the and result. Put the kSnailProbeOffset lines before
  the kSnailProbeStep lines so the shared d*4 index comes first. Use
  `t = d + ((d & 4) ? -1 : 1);` so the last block also needs no copy var.
- _spu_note2pitch with gccdbg g: q (ns/12, r92, 5 refs / 11 live, pri 9090) is allocated before the idx copy (r81, 3/6, pri 5000) and takes v1. The target has them the other way round. Giving idx two more refs matches exactly: `idx = _spu_note_table[idx]; pitch = ((u_short)idx * _spu_fine_table[fine]) >> 16;`. The coordinator accepted this table lookup in place, so 5CD44 is MATCHED and promoted. The permuter's do{}while(0) works for the same reason (loop-depth-weighted refs).
- _SsSndTempo with gccdbg g: the sep_no copy (r72, 2 refs / 59 live, pri 338) is allocated last. The target gives it a2 ahead of offset r90 (pri 5000) and base r82 (pri 3478). Priority alone cannot get there (it would need about 12 refs), so the target must have a2 conflicting with r90, or a preference. Solved: it was a preference. 2.8.1's prune_preferences checks conflicts in both directions, and the lib cc1 now has that change (global-prune patch, docs/LIBS.md). The function matches with it.
- _SsVmKeyOnNow (_SsVmKeyOnNow-style vol/pan): Ghidra showed each pan byte loaded once and reused in both branches. One `u_char pan` local, reloaded for vag_pan/mpan/pan in turn, replaces the three `(u_char)_svm_cur.x` casts and takes it from 71 to 40. The permuter gets 15 with a junk `new_var = vi + 2` (rejected). It shows the target keeps each _svm_sreg_buf[vi+k] address folded instead of cse relating &D+0/&D+2 to a register holding &D+4.
- SpuSetCommonAttr with gccdbg g: the target needs vol_l above r92 (pri 4285) and vol_r above mask (2608). That takes 8 refs each instead of 7. Moving the init, removing the init, a separate `&= 0x7FFF` and dropping `all` give no ref without also changing the code. Testing vol_l itself in the clamp gets the priorities but changes the code (60).
- _SsVmSetSeqVol: the target hoists &_svm_sreg_buf into fp and keeps `1` (for 1<<i and `== 1`) inside the loop. Ours hoists the 1 into fp and adds 8 bytes of frame. The vol expression order and the max-of-l/r forms do not change this.
- Round 6 (lib): SpuSetCommonAttr MATCHED by splitting `case 0: default:` into a `case 0:` and a `default:` with identical bodies (`vol_l = attr->mvol.left; vmode = 0; break;`). jump2 cross-jumps the two copies into one block after register allocation, so the code is unchanged, but flow counted the extra set: vol_l/vol_r go from 7 to 8 refs, and floor_log2 jumps from 2 to 3. General rule: when gccdbg shows a variable one ref short, look for a natural duplicate statement that cross-jumping merges later (identical switch arms, identical if/else tails).
- vmNoiseOn MATCHED: the draft had the wrong order of statements and local types. Use the PsyQ order: seq_sep_no copy first, `vab_vol = mvol * 0x3FFF`, `seq_left = vol * vab_vol / (127*127)`, `seq_right = seq_left * mvol * vag_vol / (127*127)`, `seq_left = seq_right` before the `!= 0x21` test, pan locals `u_long` read through `(char)` casts, `voice_index = vc` (int) for the sreg index, `int lo/hi` masks. The SEQ voll/volr need `(u_short)` casts (lhu).
- _SsContDataEntry: the real source keeps a dead `below_center` flag (`below_center = 0; if (control < 64) below_center = 1;`) at the top of the loop body, with identical `if (below_center)` arms in RPN cases 1 and 2. loop.c hoists the dead `sltiu` into s5, which explains the target's unused `sltiu s5`. Also `vagAtr.pbmax/pbmin = control & 0x7F` as two statements, `shift += fine` / `center += coarse` with u_short locals, `return` after each branch, and `unk1B == 16` tested first. The `fn` parameter of the _SsFCALL_ccentry entries must be int-sized (not short), or the 0x1A load is done twice. This takes it from 87 to 24. The 24 left are only the frame (0xB0 vs 0xA0): see the next point.
- Spill slot size (lib cc1): stock 2.7.2 reload1.c alter_reg gives a pseudo spilled by global alloc (from_reg == -1) an 8-byte slot (`assign_stack_local (..., -1)` = BIGGEST_ALIGNMENT). The target packs such slots 4 bytes apart (E7F4: 0x68/0x6C; 5B04: vars=8 for two `use` leftovers). With `inherent_size == total_size ? 0 : -1` as the alignment argument (patch in scratchpad/ref/gcc-2.7.2.3-reload-slotalign.patch, NOT applied to tools/patches), _SsContDataEntry matches exactly, _SsVmSetSeqVol goes from 32 to 10, and checkc on all src/lib/*.c still gives 392 match / 0 differ.
- Combine `(use (reg))` leftovers: when combine deletes the set of a reg whose REG_DEAD note can't be placed, it emits `(use (reg N))` at the block start. N then has refs but no class (ST_REGS or none), global gives it -1, and reload gives it a stack slot. These explain unused 8-byte gaps in lib frames (struct-by-value first-word packing in E7F4, signed /63 sign fixes that combine dropped in 5B04).
- _SsVmSetSeqVol: computing `l = l * l / 0x3FFF; r = r * r / 0x3FFF;` into the locals and then storing (instead of storing the expressions) moves the hoisted `1` out of fp and puts &_svm_sreg_buf there (247 -> 37). `vol = ... / 127 * 0x3FFF;` as one statement before `vol = vol * mvol / 16129` fixes the next block's registers (-> 32 with stock cc1, 10 with the slot patch).
- _SsVmKeyOnNow: cse rewrote `_svm_sreg_buf[vi + 0]` and `[vi + 1]` as offsets from a register holding &_svm_sreg_buf[2] (use_related_value), so the stores were not folded into `lui at / sh %lo(sym+k)(at)`. The target's relocations name three symbols, _svm_sreg_pitch/_svm_sreg_buf/_svm_sreg_volR; declaring them as separate externs (`_svm_sreg_pitch[vi] = pitch; _svm_sreg_buf[vi] = left; _svm_sreg_volR[vi] = right;`) stops cse relating them and takes it from 40 to 6 aligned. Left: reorg fills the `!= 0x21` beq delay slot with the `lui` of the 0x40011 magic instead of `mult a0,a0`.
- _SsVmSetVol: int seq_sep_no/vab_id/prog params with `(short)` casts in the compares, the `vol[]` byte read as `(short)` in both tests, and the voice-gain recomputed after the `vol != volume` block (PsyQ quirk) take it to 44. Left: count (s7) vs pan (s6) needs pan at 7 refs (5 now), and the hoisted (short)seq_sep_no / (short)vab_id copies need the seq copy allocated first (live 195 vs 194). `do { if (pan == 0) pan = 1; } while (0)` plus a double do/while around the mpan read reaches 16 (not natural).

### Round 7 notes (agent)
- cse follow-jumps stops at NOTE_INSN_LOOP_END in cse1: if the target reuses a value across an inner loop exit but ours recomputes (or vice versa), restructure the inner loop as `for(;;){ ... if (cond) break; ... }` with the post-loop call outside (main matched this way).
- A greedy statement mover (try moving each independent store one slot up/down, keep if nmdiff improves) found `RN[0].unkB = 0;` placement in PlayerUpdateRope (37 -> 16). Cheap and worth running on large NON_MATCHING funcs.
- _SsVmSetSeqVol MATCHED: the volume chain reuses the two pan locals, like ps2sdk's `vol_factor`: `tl = mvol * 0x3FFF * (vol1 * score_vol / 127) / 16129; tr = tl * pg_mvol * vag_vol / 16129; tl = tr * voll / 127; tr = tr * volr / 127;` (tl/tr u_int). How it was found: the /16129 result was in a0 and its operand in a1, so the result was not tied to its operand by local-alloc. That means a global pseudo, and global picks a0 from the lowest preferred hard reg. The later code showed tl in a0 and tr in a1 across the pan branches, so the temps were the same variables. Rule: when a mid-expression result lands in the hard reg of a later long-lived variable, try assigning the intermediate to that variable.
- Reorg spill regs (lib cc1): in _SsVmKeyOnNow the target fills the `!= 0x21` beq delay slot with the fall-through `mult a0,a0`; stock 2.7.2 takes the later `lui` instead. The cause: mark_target_live_regs sees HI as live at the branch target. The mfhi copies come from reload, so they carry no REG_DEAD notes, and the `mult` clobbers HI. GCC 2.8.1's find_dead_or_set_registers kills every spill register that isn't needed when it passes a label created before reload (`used_spill_regs`, `max_label_num_after_reload`). Backporting that exact code (scratchpad ref/gcc-2.7.2.3-reorg-spillregs.patch: reload1.c, toplev.c, reorg.c) makes _SsVmKeyOnNow match, and checkc on src/lib/*.c stays at 394 match / 0 differ. None of the other NON_MATCHING lib drafts change.
- _SsVmSetVol: the lain decomp matches pan's refs with `do { if (pan == 0) pan = 1; } while (0);` (and a double do/while around the mpan read). The loop note raises the refs' loop depth, so pan (7 refs) gets s6 ahead of count. We have no natural form that does this (u_char copies, `pan++`, direct uses in the loop: all worse), so the draft stays at 44.
- Split-variable tell (PlayerUpdateRope, 16 -> 8): if the target does a plain `addu rX,rY,zero` where we do `sll/sra 16` on a short used as int (e.g. a divisor), combine dropped the sign extension because *every* set of that pseudo had known-small nonzero bits (set_nonzero_bits_and_sign_copies merges all sets). So the original used a separate variable there (one set only, e.g. from a u8 load). Likewise, a block whose var gets a different register than the rest of the function often means the original reused another existing local (here the first block used `n`, not `bi`).
- Add operand order: `n = bi + n` emits `addu n, n, bi` (expand_binop swaps when target == op1). Target `addu n, bi, n` means the sum went to a different variable (`d = bi + n; ...; n = ~(u8)d;`).

### Round 10 tricks (subagent)
- `&a[i][j]` address forms: `(&a[i][j])->f` (or `(a[i]+j)->f`) gives
  `(base+idx)+K` (addu; field offset in the load/store displacement), while
  `a[i][j].f` gives `(base+K)+idx` (addiu K rematerialised, then addu). Mix
  them per field to match orig.
- Extra spill / bigger frame in orig often means an extra copy variable:
  e.g. `v = vy;` used in one branch and modified in another (316F4). The
  statement position of the copy (`tx/=96; v=vy; ty/=80;`) also flips
  pseudo order / priority ties between neighbours.
- A temp computed after a loop that reuses the loop counter (`i *= 8;`)
  gets the counter's register (fade in FC30) - natural if the code reads well.
- Duplicate stores in if/else (`if (j) x = t; else x = 0;`) -> ternary
  `x = j != 0 ? t : 0;` changes the branch shape to orig's.

- Library (round 8): _spu_writeByIO matched with `void f(u_char *addr, u_long size) { u_short *p = (u_short *)addr; ...*p++ }`. The pointer param is copied into a local late, so a0 stays live past the first load and that load takes a1. A plain `u_short *addr` param is copied at entry and frees a0. The caller passes u_char * (_spu_Fw).
- A hardware register indexed by a channel, `*(volatile u_long *)(0x1F801088 + ((ch) << 4))`, gives `lui; addu; lw 0x1088` at every access, with ch<<4 shared. Written `(ch) * 16`, the MULT stays symbolic under EXPAND_SUM and memory_address forces the whole sum into one register (`lui; ori 0x1088; addu`). See dma_execute.

### Round 11 tricks (subagent)
- Scheduling across struct stores (sched1 alias rule): alias.c's true_dependence
  says a MEM_IN_STRUCT store through a varying address cannot conflict with a
  scalar (non-struct) load at a fixed address. An array element `G[1]` counts
  as "in struct" even with a constant index, so its load stays behind the
  stores. If orig hoists loads of a global above stores into local
  structs/arrays, the global is a plain scalar: split `short gExitPictureStripHeight[2]`
  into `short gExitPictureStripHeight; short gExitCaptionLayerHeight;` (ExitPictureShow, 64 -> MATCH).
  The new symbol must be pinned for nmdiff (`D_X = 0xADDR;` in
  undefined_syms_auto.txt), or else only its gp offset differs.
- loop.c leaves an invariant inside an outer loop when its register is a
  user variable (REG_USERVAR_P) that is set after a conditional jump in
  that loop (maybe_never) and used in another basic block. An address
  constant that orig hoists only out of the inner loop (s-reg loaded at
  the inner preheader), while ours hoists it out of every loop, means orig
  had a variable: `ot = gOtLiftFront; ... AddPrim(&ot[gDrawBufferIndex], d);`
  inside the inner loop (LiftDrawFrontWall -> MATCH). `ot = &gOtLiftFront[idx]`
  does not work, because the base must be the variable.
- Edge-trigger pad: orig `lw v1; nor v0,zero,old; move old,v1; and v0,old,v0`
  is `trg = gPadRaw & ~pad; pad = gPadRaw; if (trg & 0x8C0) break;`
  (one CSE'd load, pad keeps one register across iterations).
- `*(int *)&a.r0 = *(int *)&b.r0 = expr;` (chained) in place of a `c` temp
  fixes the a2/a3 swap of the colour value (FC30).
- reload spill-reg choice (order_regs_for_reload): the hard reg whose
  global-allocated pseudos have the fewest total refs is taken as the spill
  register, and its pseudos go to the stack. A param that ends up in its arg
  slot with `lw s7,0x88(sp)` reloads (CollideMove16x32) means s7 had the fewest
  refs in orig.

### Lib round 9 tricks (subagent)
- A "symbol" in a draft that no other file uses can be the real array minus a
  folded constant index. _SpuSetAnyVoice used D_800BB630, but
  that is `&_spu_RQ[-0xC4]`, with _spu_RQ (0x800BB630 + 0x188).
  Write `_spu_RQ[addr - 0xC4]`, as ps2sdk's `_spu_RQ[word_idx - 188]`
  does. The folded address then has the same `sll/addu/lhu` shape as the
  `_spu_RXX[addr]` arm, and jump2 cross-jumps the two if/else arms down to
  the base load alone (`lui a0; addiu a0; bnez; lui a0; lw a0`). Without it,
  CSE carries `addr*2` from a shared prologue into the switch cases.
- The order of volatile loads inside one expression: in
  `((rq[a2] & 0xFF) << 16) | rq[a1]`, rq[a2] is loaded first. Putting each
  load into its own temp statement made sched1 interleave the address math
  differently in each arm, and that broke the cross-jump (32 -> MATCH).
- An `xor v0,a1,v0; bgez; move a1,v0` checksum loop followed by `sb v0` means
  a `u_char` accumulator (_card_format). An int one gives `xor a1,a1,v0`.
- `andi rX,a0,0xFFFF; srl rX,12; andi 1` next to `sll a0,16; srl a0,31` on the same argument = one `short` parameter with plain mask tests (PracticeMoveSelection, 17 -> MATCH):
  `(pad & 0x1000) != 0` is narrowed to HImode, so the shift zero-extends pad; 0x8000 does not fit a short, so `(pad & 0x8000) != 0` is done in int on the sign-extended value.
  The cached locals in the draft (`m = -1`, `idx = G`, `info = &tbl[G2[G]]`) had to go too: cse shares -1, the global load and the row address by itself.
- SpuSetVoiceAttr MATCHED (supersedes the "12 insns still differ" note above): for `reg = (reg & MASK) | ((a | b) << n)` on a volatile halfword, load it into a u_short local as its own statement (`adsr = RAW[i]; RAW[i] = (adsr & 0xFF) | ((rate | mode) << 8);`) and make the or-ed operands int-sized (u_long rate, mode).
  The separate statement keeps the lhu ahead of the `or`, and the wide operands keep `or` then `sll`. u_short operands leave 1-3 insns, a u_long adsr leaves 15-16. Tell: `lhu; nop; andi v1,v0; or; sll; or`.
- An insn that the target moves far down into a branch delay slot (_spu_t: the `ori` of a constant, ~25 insns after its `lui`) comes from reorg's backward scan in fill_simple_delay_slots. A volatile access crossed by the scan blocks it, but the flag is assigned per MEM, not OR-ed, so the access nearest the candidate decides (volatile DMA stores further down did no harm). An unfilled slot can therefore mean a wrong `volatile` on a plain global.
- _spu_t matched that way: _spu_dma_addr (_spu_transfer_addr) is not volatile. One `arg` local takes both va_arg values, so cse loses the stored value and the global is reloaded without `volatile`.
- SpuMalloc: a `list[k].f` reload with no visible store before it means a global was stored earlier in the source (`g = k + 1; list[g].f = ...`); sched moves that scalar store down later. The reverse, a field value kept across a `list[]` store, means it was computed into a local before the store.
- FloorPistonDraw (matched): the last tie broke by indexing an array: `gCameraYByDepth[0x20]` instead
  of the scalar `gCameraCenterY`. An array ref is split into two RTL insns (high, lo_sum) where a small
  extern scalar is one, with the same final lui/lh. The extra insn lengthens every pseudo live
  across it, which lowers short-lived ones most: try it to flip a global-alloc priority.
- LoadLiftAdd: a dead `addu rX,rN,zero` right after `n = 0` can be `x = 0`, not a copy of n: reload_cse_regs replaces the constant with a register that
  already holds it. The set outlives its uses when combine folds them after flow (all uses are tests or extensions of a short/u8 known to be 0, in a
  later block, where cse cannot see the value). `short a; a = 0; ... if (a != 0) o->a[0] = a;` matches exactly, with at least 2 uses (with 1 use local-alloc drops it).
  Not merged: the branch never runs. The matching copy is scratch/sw/LoadLiftAdd/match/code_8002FE30.c.
- _spu_pitch2note matched: `(u_short)f / 128` + `(u_short)f % 128` keep one shared `andi 0xFFFF` (the mod expands on the zero-extended value), while `(u_short)f & 0x7E` is narrowed to HImode by the C front end and masks f directly. `a + (b + 1)` is reassociated by fold; writing `a + 1 + b` is what gives `addiu t,b,1; addu d,a,t`.
- _SsVmDoAllocate (lib, combine): a target `addu v0,base,idx; sh v,2(v0)` where the draft gives `addiu v0,base,2; addu v0,idx,v0; sh v,0(v0)` is a combine split of a store address. 2.7.2 find_split_point only splits SET_SRC, 2.8.1 also SET_DEST. Patch tested in a private cc1, not applied: scratch/sw/_SsVmDoAllocate/diag/gcc-2.7.2.3-combine-splitdest.patch (matches this function; no other src/lib function or draft changes).
- _SsGetSeqData MATCHED: a two-way s-register swap (score s3 / status byte s2) came from reusing one u_char for the status byte and for later data bytes. With a separate block-local `note`, local-alloc takes s2 for it before global runs, so score gets s3 and the status byte then shares s2. Also `data = *p++; f(a, b, data);` with one `data` shared by the switch cases (instead of `f(a, b, *p++)`) schedules the `sll/sra` of b ahead of the function pointer load, which decides how much of the call tail jump2 cross-jumps.
- _card_format MATCHED, two general tricks. (1) An inline's `return 0` placed out of line after the caller's error exit (`j` back into the join) means the exit test is inside the retry loop: `for (;; r++) { if (r >= 8) return 0; ... }`, not `for (; r < 8; r++)`. loop.c then moves the exit block out, and the counter's init is not sunk to its use (loop depth 1).
  (2) `lui/addiu` of the same symbol redone for each call argument, with no label between the calls, means the calls sit in one inline that takes the address as a parameter. The constant goes straight into the arg register, so cse has no pseudo to share.
- Reload of a global after a small `if`: when the target reloads it but ours reuses the earlier load, cse2 skipped the block. Write if/else with both arms assigning a SHORT separate from the int already computed (`sx = (nx >> 8) - 6; else sx = (nx >> 8) + 5;`). The `(short)` add is two insns before combine, so jump.c cannot hoist an arm, the join label ends the cse path, and the first arm becomes a no-op move that disappears (CollideMove12x12, MATCHED; supersedes the "unsolved" note above).
- A shared `x = 0` in a delay slot before a common label may be ONE statement after the if/else, not one per exit: cross-jumping hides the copies, but they inflate the refs and priority of x (CollideMove12x12, s7/fp).
- ObjectUpdateAll (matched): an s-register swap caused by one missing address reference can mean a `goto` tail is really a
  `static inline` helper called twice; the copies cross-jump after reload but both count as refs in global-alloc.
  A `bnez` slot filled from the fall-through where ours steals from the target points to a loop-exit branch, i.e. a do/while(0) macro.
- Shared-variable tell (LiftDrawSides MATCHED, 29 -> 0): two far-apart diff clusters where the target uses the same odd register (a3 for the camera y
  and, 180 insns later, a3 for `y & 0xF` although v1 was free) mean one source variable with both uses. Its summed refs lift it in global alloc and
  fix every later pick. Either change alone gave 0 improvement (29), both together 6; setUV4 statement order (u0,v0,u1,v1,...) fixed the rest.
- RopeProbeLure MATCHED: two s-registers that look like shared pointer locals (`qx = &dx[k]`, set on two paths and used after the join) were CSE'd `&dx[k]` / `&dx[k + 1]` address pseudos in two duplicated hit tails, cross-jumped after allocation. If a "pointer local" draft matches except for s-register order, write `arr[k]` plainly and duplicate the tail.
- dma_execute (MATCHED). sched1 gives LAUNCH_PRIORITY only to a pseudo set exactly once (birthing_insn_p). If the target computes a value well before its use instead of just before it, write it in steps on one variable (`bit = 1; bit <<= n;`), so it is set twice and stays in source order. `ch << 2; += 3` keeps one register, `ch * 4; += 3` goes through a temp.
- A loop note inside a basic block is a full scheduling barrier (sched_analyze_insn). If nothing in the target moves above some statement, that statement probably came from a `do { ... } while (0)` macro.
- `x = *r; *r = x | m;` in both arms of an if/else makes x a global pseudo: local-alloc then ties the result to the mask (`or v0,a0,v0`) and gives the pointer v1. With `*r |= m` the byte is block-local and the order differs.
- (DataUnpack) `sX = p` copied after a hoisted loop address means a strength-reduced `p[count]`, not an explicit `out = p` pointer. An `addu rX,zero,zero` that is not a copy of an already zeroed register means the modes differ (short/char vs int), because reload_cse only reuses same-mode zeros.
- (DataUnpack) A `return` written inside an inlined helper's loop counts at that loop depth in the caller's refs: `for (;;) { ...; if (next == NULL) return NULL; }` vs `do {} while (next); return NULL;` gives the same code but one more ref, which can flip an s-register pair.
- MenuRunMode (matched): a `goto` loop gets no loop-depth weight in refs. When a set of hoisted/loop pseudos all lose near-ties, turn the goto loop into a real `for (;;)` + break. If the exit test then rotates to the loop bottom (expand_end_loop), declare a real local (`short i;`) in the loop body: the block note stops the rotation and the code stays in place.
- SpriteDrawPinched MATCHED: a stack parameter used directly has a memory REG_EQUIV, and update_equiv_regs doubles its live length (its global-alloc priority halves). A copy (`SprDef *d = dv;`) loses
  that and jumps ahead of the other s-registers. If a stack-param pointer lands in a too low s-reg, give the parameter its real type and drop the copy. A temp in one register and `temp - 1` in another at a
  join (`addu v1; ...; addiu s1,v1,-1`) can be `u1 -= 1;` at the end of both if/else arms: cse keeps the SI temp, jump2 merges the copies, and the extra set raises u1.
- RopeDraw (MATCHED, 91 -> 0): (1) two registers stepping the same pointer in a loop, one passed to AddPrim, come from `p->f = ..; AddPrim(ot, p++);` with no `q = p++` copy (the second one is loop.c's giv). (2) `arr[i].x` written at each use loads the array base before the index (ARRAY_REF inside COMPONENT_REF); `v = &arr[i]` computes the index first and swaps v0/v1.
  (3) `cnt--; if (cnt <= 0) break;` followed after the loop by `if (cnt <= 0)` is jump-threaded to the outer exit; `if (--cnt <= 0)` tests the SImode temp, so thread_jumps fails and the branch lands on the second test. (4) Loop-carried `nx = ax; ny = ay;` belong together at the loop end: global-alloc coalesces the pair whose lives do not overlap.

- PegRowDraw (matched): if the target has `addiu t,b,-c; subu r,a,t`, write `a + c - b`. fold rewrites (a+c)-b to a-(b-c), and rewrites a-(b-c) to (a+c)-b, so the source shape is the opposite of the asm.
- Operand order of a compare (`y + 0x1F > cam` vs `cam < y + 0x1F`) sets which side is expanded first. That changes a LUID tie, so live ranges and registers for a whole block (89 -> 6 here). Try the swap early.
- sched1 "birthing": `(set (reg) ..)` of a once-set pseudo gets top priority, but a short local's arithmetic is `(set (subreg:SI (reg:HI)) ..)` and does not (nor does a pseudo set twice, e.g. `m = 0xF; .. m <<= n;`). Making a local short, or splitting its set, moves its whole chain earlier and changes local-alloc overlaps (MapTestBox4, 22 to 7).
- Two `= 0` stores where one comes out as `addu a3,t2,zero`: reload_cse reuses a register already holding 0 in the same or a wider mode. Two separate `addu rX,zero,zero` mean the first variable is narrower (char hit, short best).
- Dead if/else chains leave allocation traces (_SsVmSetVol): flow deletes the dead arithmetic in the arms, but the condition's insns, the branch and the `j` stay counted (refs, live length) until jump2 removes them. Several variables each one in-loop ref short, plus constants hoisted by loop.c for a single visible use, point to an overwritten first copy of the calculation in the original.
  _SsVmSetVol matches (0 diffs, no do/while) when the whole gain/pan calculation is written twice, the first result unused, with the gain also computed in both arms of the `vol` test. NOT merged: it is dead code, which the rules ban. Copy: scratch/sw/_SsVmSetVol/match_dead/lib/.

- SpriteSetLoad (MATCHED, 92 -> 0): two disjoint-lifetime values sharing an s-register are a hint of one reused local when gccdbg `g` shows the later one a few refs short: here the CLUT loop reuses i, x, w and q of the sprite loop, and each merge fixed one register.
  A register parameter that is spilled while the target keeps it in fp: the param pseudo has a REG_EQUIV and its live length is doubled. `void *data` plus `p = data;` halves it. Put the copy after another statement (`first = G; p = data;`), else cse folds it into the param insn and the prologue order differs.
  `lh` of a field into a reused short local needs the `G++` store before it, not after, or combine cannot merge the load into the sign extension.
- A shift temp (`n << 16`) in an s-register that no later insn reads, plus 8 unexplained frame bytes: the source divides an even value, `n / 2` (n = x * 2 + 2). combine drops the sign-bit add because bit 0 is known zero, but leaves `(use reg)` at the block label, so the temp still crosses the call. Do not write `n >> 1` or add a pad[] (CardLoadReplay, 21 -> 4).

- LureDraw (matched): PsyQ-style setXY0/setWH/setUV0 macros on `&o->spr[idx]` (u0/v0 last), so the shorts loaded from the table are not folded into an `lbu`. `short`/`int` u with `p->u0 = u - 0x80` gives `addiu -0x80`; a `u16` u gives `addiu 0x80`. A sum read by inline-helper args is placed next to its store by sched1; `sx = x + t->x;` before the stores keeps it early.
- PlayerDraw (127 -> 10, only the frame left): `addiu v0,x,-2; andi v0,31; addu s0,v0,zero` plus a later `sll/sra` re-extension of s0 means the short was set in two arms that jump2 cross-jumped; write the full expression in both arms.
  `li rX,0xA0` next to `addiu rY,w,-0x60` = plain literals (`u0 = 0xA0; u1 = 0xA0 + w;`) with a SIGNED w; a u8/char `u` local gives the same constant twice. Literals also make the constant a local-alloc pseudo that takes a3 before global-alloc runs.
- MapMoveBox4 MATCHED: an unused 4-byte hole between spill slots is a ghost pseudo. When combine finds an operand known to be 0 it drops it and emits `(use X)`; X gets class ST_REGS, no hard reg, and a stack slot, and each USE adds 1 to the live length of everything live there (here fl 201 -> 203, which moved it from s7 to fp).
  Source: `hit = 0; ... return (hit << 16) | (u16)fl;` where hit is never changed (same return as CollideMove12x12). A division of a known non-negative value also does it (NameEntryDrawGlyph). scratch/sw/MapMoveBox4/ghost.py lists such pseudos.
  Also: `beqz` over the rest of a loop body with its slot filled from the fall-through means do/while; in a `for` the skipped-to label sits before NOTE_INSN_LOOP_VTOP and reorg predicts it taken.
  `(short_var & 0x3FFF) | 0x8000 | (int & ~0xFFFF)` puts the `ori 0x8000` on the other operand, while 0x4000 (fits a short) stays with the var: tells short from u16.
- sched.c pending-list flush (PlayerUpdateRope): a store is made to depend on every earlier memory ref in its block when more than 32 refs are pending, so in blocks with 30+ loads/stores count the refs (gccdbg s) before permuting statements: one ref more or less moves the flush. PlayerUpdateRope needs the flush at exactly 32 pending refs; a cc1 with `>= 32` instead of `> 32` fixes it and changes no matched game function, `>= 31` breaks SoundPlaySe.
- StageLoop MATCHED (453 -> 0): in a huge loop, a constant or address that the draft hoists and the target rebuilds at each use (`addiu v0,zero,1`) can mean loop.c's insn_count is too low.
  The missing insns were duplicated source tails (the exit code in each switch case, AddPrim calls in each draw branch) that jump2 merges later. Undoing `goto skip` sharing took it from 213 to 22.
  Splitting a function-wide pointer/short into block locals (`StageDef *p; short ev;`) then fixed the last v0/v1/a0 swaps.
- RopeUpdateAnchors MATCHED (719 -> 0, no sweep). Separate `s0/a0/a3 = &s[k]` at each basic block: write `(s + k)->f`, `(s + k + 1)->f` every time instead of a pointer local. A temp plus copy in `x = c ? 1 : -1` means c reads x (expand cannot use x as target).
  `v0 = 0; bnez v0, ret; li v0,1` is a combine-folded test whose taken branch is a `goto` (`if (cond) goto stuck;`); with an inline `return 1` the jump disappears.
  A loaded table value kept in an s-register across a call, but loaded after the other argument loads: the table is `const` (cse keeps unchanging memory across calls), used inline with no local. `abs` pattern needs `x >= 0 ? x : -x`.
  A global read with `lui/%lo` in one function and `$gp` in another: an alias scalar symbol, not `arr[n]` (array refs are MEM_IN_STRUCT and change sched order).
- Base-first `addu a0,sN,idx` for a constant array base whose lui/addiu sits in the same block (LiftDrawFrontSprite, exact form in its header): cse1 and cse2 both swap it unless a join label precedes it, and that label must vanish before flow.
  Signature of an if/else on a variable that is always 0 but is set twice (`v = 0; if (f) { c = 5; v = 0; }`): cse1 cannot fold the test, cse2 can. The base must be a pointer local set above the test. Same family as the dead variable in LoadLiftAdd.
- A local value that local-alloc should tie to its input but the target keeps in another register, with no branch in sight: the source had an `if` there whose body was a dead store. flow deletes the store, the branch still makes the value live in two blocks (global-alloc), jump2 deletes the branch. An `if` whose store is a never-used variable does not do it (removed right after cse1) (CardLoadReplay).
- PlayerDraw matched (supersedes "only the frame left"): RECT at the frame start plus up to 8 untouched bytes can be a larger struct that begins with a RECT (here a 12-byte SprEnt { RECT rect; int off; } used as the upload descriptor). Frame-only evidence, so say so in the header.
  `s = (c ? x + 2 : x - 2) & 0x1F` misses the final `addu rX,v0,zero`; `(x + (c ? 2 : -2)) & 0x1F` gives it.
- One-trip loops (RopeFindCorner): a loop whose back edge is unreachable (`do { .. break; .. return -1; } while (0)`, `for (;;) { .. return -1; }`) keeps its LOOP notes. flow.c still weights refs by that depth, but loop.c hoists nothing. If the target allocates as if inside a loop yet reloads table addresses and constants there, look for such a block; a goto loop gives no weight, a real loop hoists.
- `mflo` into a high callee-saved register can be a product pseudo left in LO and reloaded: inline the product instead of naming it.
- Step code written out in every if/else arm is merged again by jump2, but its refs raise the variables' global-alloc priority.
- CollideMove16x32 (1055 insns) MATCHED by diagnosis. All pseudos of a scan loop allocated too late compared with the rest: the scan was a do{}while(0) macro (one more loop-depth unit per ref). An insn that sched will not move over its neighbours marks such a macro border.
- Two adjacent tests of the same flag (`if (d && r) ...; if (d && !r ...)`) are joined by thread_jumps. If the target keeps both, the first one was written with an embedded assignment: `if ((d = x >= a) && r)`.
- Swapped operands of `(flags & 0xFF3F) | m`: with a signed short `flags`, ~0xC0 is not an andi constant, so combine builds and+ior from three insns and puts the `and` first. With u16 the order is reversed.
- _SsVmSetVol MATCHED with a small residue (supersedes the entries above): the gain in the `vol` block plus an overwritten clamp `balance = voice.pan; if (balance < pan) balance = pan; balance = pan;`. How to size such a residue: from `gccdbg.py g`, work out how many refs (one in-loop ref = 2) and live insns each misordered pseudo lacks, then look for ONE dead condition that reads all of them (`<` counts one insn more than `!=`).
- RopeFindCorner MATCHED with ordinary loops (supersedes the "One-trip loops" entry above). Ref weights of a loop but table addresses reloaded inside: loop.c doubles insn_count for every value already moved out of an inner loop (`moved_once`, "halved since already moved" in the -dL dump), so moving one global out of all levels makes the next candidates "not desirable".
  The draft had copied that global and a table address to locals (`stride`, `T`) before the loop, which removes the doubling. A load or address sitting right before a loop label can be the work of loop.c: use the global itself inside the loop.
  An index-first `addu v0,v0,base` on such a base is another sign that the source names the table and not a pointer local.
- PlayerUpdate (2395 insns) MATCHED by diagnosis. A global loaded twice (lhu and lh) where the target loads it once: check its declared signedness against the TU that defines it (short vs u16) before adding temps.
- Size a missing ref weight before looking for its source: list refs/live/priority of the callee-saved allocnos in `gccdbg.py g`, find which order fails and by how much, then look for the block whose refs feed exactly those pseudos (here one inner `do { ... if (!y) break; ... } while (0)` step raised s0/s4/y together).
- PlayerUpdateRope, how the last two differences closed: list the allocation order (gccdbg) and ask what each losing variable *conflicts* with. The loop only matched when the leftover length was an `int` that ranked above `removed` but could not take $a0. A variable gets such a conflict from any other place where it is live while $a0 is being set, so the fix was one more use of the same variable far from the loop. A script that tried `(m = expr)` on every sub-expression (1070 variants, 11 s) found the place at once; permuting the loop itself never could.
- sched1 only treats an insn as "birthing" (scheduled late) when its destination has exactly one set in the whole function. Two loads that swap for no visible reason mean one destination is a reused variable and the other is not.
