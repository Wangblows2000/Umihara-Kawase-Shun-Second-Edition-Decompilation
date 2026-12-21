# PsyQ libraries in SLPS-02549: identification and matching plan

Scope: `0x800502E0..0x80067164` (476 functions in `asm/lib/text.s`, rodata
`asm/lib/rodata.s` from `0x80010AAC`). Function names come from
`docs/psyq_symbols.txt`. Scratch work for this study (test C files, a copy of
fdiff with extra options) is in
`/tmp/claude-0/s/384386846328/scratchpad/l1/` (it may be cleaned up; the
results that matter are below).

## 1. SDK version

Evidence in the executable:

| string | where | meaning |
|---|---|---|
| `$Id: sys.c,v 1.140 1998/01/12 07:52:27 noda Exp yos $` | rodata 0x80010D1C | libgpu sys.c |
| `$Id: bios.c,v 1.86 1997/03/28 07:42:42 makoto Exp yos $` | rodata 0x80011164 | libcd bios.c |
| `$Id: intr.c,v 1.75 1997/02/07 09:00:36 makoto Exp $` | rodata 0x8001144C | libetc intr.c |
| `Library Programs (c) 1993-1997 Sony Computer Entertainment Inc., All Rights Reserved.` | .data 0x8007D628 | library banner |

libsnd, libspu, libpress, libapi, libc and libcard have no id strings.
The newest date is libgpu (1998-01-12), so the SDK is no older than early
1998. With the "1993-1997" banner this points to **PsyQ 4.3** (or 4.2).
This is not confirmed: no PsyQ `.LIB` files are on this machine. If a
PsyQ 4.3 `LIBGPU.LIB` is found, its `SYS.OBJ` id string settles it.
Not linked: libgte (no COP2 instructions anywhere), libmath, libcomb, libmcrd,
libgs.

## 2. Compiler and assembler (verified by byte matches)

**Result: the library C objects are GCC 2.7.2 output, assembled by an ASPSX
that fills delay slots itself. They are not GCC 2.8.1 like the game code.**
This config matches all 15 small functions tested, from 7 libraries:

```
cc1:   tools/gcc-2.7.2/cc1   (GNU 2.7.2.3, already built in the repo)
flags: -quiet -O2 -G0 -mgas -mips1 -mcpu=3000 -g0 -w
       (builtins ON since round 7: CD_cachefile inlines strcpy(name, ".")
        as sh / lh+lb block moves; dropping -fno-builtin changed no other match)
       (no -msoft-float, no -mgpopt, no -msplit-addresses)
maspsx: tools/maspsx.py unchanged (run it with -G0 when an object has .comm data)
as:    mips-linux-gnu-as ... -O2 -G0      <- -O2, not the game's -O1
```

| function | lib | 2.7.2 -G0 as -O2 | 2.7.2 as -O1 | 2.8.1 (game flags) |
|---|---|---|---|---|
| GetTPage, SetDefDispEnv, SetPolyFT4 | libgpu prim objs | MATCH | MATCH | MATCH |
| SetSemiTrans | libgpu | MATCH | MATCH | DIFF (branch layout) |
| DrawSync | libgpu sys.c | MATCH | DIFF (`jr ra` slot) | MATCH |
| CdIntToPos | libcd | MATCH | MATCH | MATCH |
| SpuSetTransferMode | libspu | MATCH | DIFF (`jr ra` slot) | DIFF |
| SpuSetKeyOnWithAttr | libspu | MATCH | DIFF | MATCH (tested with as -O2) |
| SsVabOpenHead | libsnd | MATCH | MATCH | DIFF (prologue scheduling) |
| SsSeqClose | libsnd | MATCH | MATCH | DIFF (epilogue) |
| ResetCallback | libetc intr.c | MATCH | MATCH | DIFF (epilogue) |
| PadRead | libetc | MATCH | MATCH | MATCH |
| bcopy, memset, toupper | libc | MATCH | - | DIFF (bcopy) |

What rules out the other setups:
- **GCC 2.8.1** schedules `sw $ra` and the epilogue differently and lays out
  if/else differently (SetSemiTrans, SsVabOpenHead, ResetCallback, SsSeqClose,
  bcopy).
- **Assembler delay-slot filling**: 2.7.2 emits the final `j $31` (and some
  other branches) in `.set reorder` mode. The original ASPSX then moves the
  previous instruction into the slot, even the second half of a
  `lui $at / sw %lo($at)` store expansion (SpuSetTransferMode:
  `lui $at; jr $ra; sw $v0,%lo(..)($at)`). GNU as with `-O2` does the same.
  The game build uses `-O1`, which leaves a `nop` there.
- **-G0**: no library function uses `$gp`. Only startup, setjmp and longjmp
  touch it, and they are hand-written asm. All library globals are
  `%hi/%lo` absolute (`lui $at` stores), so use `-G0` and give maspsx `-G0` as well.
- **No -msoft-float**: CdControl keeps the loop constant `-1` in `$fp`
  (hoisted out of the loop). This happens only without `-msoft-float`. The
  game needs `-msoft-float`, the libraries do not. This is the only
  function that tells the two apart so far.
- Epilogue `addiu $sp; jr $ra; nop` (ResetCallback, SsSeqClose, GetVideoMode)
  and filled epilogues (DrawSync, PadRead) both come from this same setup.
  Whether as -O2 can fill the slot depends on the code before it, so it is
  not a sign of a different compiler.
- libgcc-style `div` expansion: the libraries use the same ASPSX
  `div $0,a,b; bnez; nop; break 7` form that maspsx already emits.

Not matched yet (source shape, not toolchain):
- `CdControl` (0x80056130): frame, register set (`$fp`, s0-s7) and body
  layout match. The open part is the return value, which the original
  computes as `$s7 + 1` (`$s7` = 0 on success, -1 after the retry loop).
- `strlen` (0x80051374): the original keeps `j test; nop` loop entry after a
  `beqz s, ret0`. 2.7.2 merges the jumps. Another source form is needed.

GCC 2.6.3 cc1 (mips-dec-ultrix target, little-endian) was built in
`/tmp/claude-0/s/384386846328/scratchpad/l1/g263/b/cc1` to test libc. It
was not run because auto mode blocked running it. It is not needed:
bcopy, memset and toupper match 2.7.2.

Matched sources (fdiff names: GetTPage=func_80055B74 etc.):

```c
u_short GetTPage(int tp, int abr, int x, int y)
{ return ((tp & 3) << 7) | ((abr & 3) << 5) | ((y & 0x100) >> 4) | ((x & 0x3ff) >> 6) | ((y & 0x200) << 2); }

DISPENV *SetDefDispEnv(DISPENV *env, int x, int y, int w, int h)
{ env->disp.x = x; env->disp.y = y; env->disp.w = w; env->disp.h = h;
  env->screen.x = 0; env->screen.y = 0; env->screen.w = 0; env->screen.h = 0;
  env->isrgb24 = 0; env->isinter = 0; env->pad1 = 0; env->pad0 = 0; return env; }

void SetSemiTrans(void *p, int abe) { if (abe) ((P_TAG *)p)->code |= 2; else ((P_TAG *)p)->code &= ~2; }
void SetPolyFT4(POLY_FT4 *p) { setlen(p, 9); setcode(p, 0x2c); }

int DrawSync(int mode)
{ if (GPU_debug_level >= 2) GPU_printf("DrawSync(%d)...\n", mode);   /* D_8007CFCA, D_8007CFC4 */
  return (*gpu_iface->sync)(mode); }                                 /* D_8007CFC0, slot +0x3C */

CdlLOC *CdIntToPos(int i, CdlLOC *p)
{ int min, sec, sector;
  i += 150; sec = i / 75; sector = i % 75; min = sec / 60; sec = sec % 60;
  p->sector = ENCODE_BCD(sector); p->second = ENCODE_BCD(sec); p->minute = ENCODE_BCD(min); return p; }

void SpuSetTransferMode(long mode)
{ long m; switch (mode) { case 0: m = 0; break; case 1: m = 1; break; default: m = 0; break; }
  _spu_trans_mode = mode; _spu_transMode = m; }                      /* D_8007E808, D_8007E7B4 */

void SpuSetKeyOnWithAttr(SpuVoiceAttr *a) { SpuSetVoiceAttr(a); SpuSetKey(1, a->voice); }
short SsVabOpenHead(u_char *addr, short vabid, long sb)             /* 3rd arg is passed through */
{ return _SsVabOpenHeadWithMode(addr, vabid, _SsVabDummy, sb); }
void SsSeqClose(short seq) { _SsSndClose(seq); }
int ResetCallback(void) { return intr_iface->f[3](); }               /* D_8007E708 */
u_long PadRead(int id) { PAD_dr(); return ~pad_buf; }                /* D_800BB7A0 */
char *bcopy(char *s, char *d, int n) { char *r; if (s == 0) return 0; r = s;
  while (n > 0) { *d++ = *s++; n--; } return r; }
char *memset(char *s, int c, int n) { char *r; if (s == 0 || n <= 0) return 0; r = s;
  for (; n > 0; n--) *s++ = c; return r; }
char toupper(char c) { if (_ctype_[(u_char)c] & 2) c -= 0x20; return c; }  /* table D_8006BD39 */
```

Note: `funcs.txt` sizes include the nop padding after an object's last
function, so the stock `fdiff.py` reports "target N+k / candidate N" for the
last function of every object. The scratch copy strips trailing nops on both
sides before comparing. A tool for library objects needs the same rule.

## 3. Hand-written asm vs compiled C

Hand-written. The sources are in `src/lib/asm/`; plain kernel call stubs are
`BIOS_CALL(name, table, number)` lines in the object's C file (`include/bios.inc`,
`include/include_asm.h`). `make progress` counts them apart from the C functions:
- **BIOS call stubs** (`li $t2,0xA0/0xB0/0xC0; jr $t2; li $t1,N`), 49
  functions. Each stub is its own object (16-byte padded), e.g. InitHeap A(39),
  OpenEvent B(08), FlushCache A(44), GPU_cw A(49), DeliverEvent B(07),
  PAD_dr, ChangeClearRCnt C(0A), ReturnFromException B(17), the _card_* stubs
  and malloc/free. `_96_init` (0x800503C4) is a stub followed by two data
  words (0x00007350, 0x00450000). splat emitted it as `dlabel`.
  The stub at 0x8005E3C4 (B(0x0A), WaitEvent?) was mis-split: splat merged
  it with the following C function `_SpuIsInAllocateArea`. Since round 7 the
  .s holds only the 16-byte stub, and func_8005E3D4 is C in
  src/lib/libspu_8005E3C4.c. funcs.txt and asm_templates.txt are updated too.
- **syscall**: EnterCriticalSection / ExitCriticalSection (`li a0,1/2; syscall`).
- **SN startup**: `__SN_ENTRY_POINT` (clears bss, sets `$sp`/`$gp`, InitHeap,
  main), and `__main` (`jr ra`; also compiles from `void __main(void){}`).
- **libapi pad/card BIOS patchers**: `ChangeClearPad` (B(5B) stub plus a
  hidden entry at 0x80051594), `func_800515A0`, `func_800518F4`/`func_80051908`
  (jump through a saved pointer), `_patch_pad`, `_remove_ChgclrPAD`,
  `_patch_card_b0` + `func_80051A88/80051AB4/80051AF8` (code copied into BIOS
  RAM, `lui $t0,0`, t7-t9, `jr $v0`), `_patch_card`, `_patch_card2`,
  `_copy_memcard_patch`, `_ExitCard`. These save `$ra` to a global, call BIOS
  with `jalr $t2`, use `addi`. They are not compiled code.
- **setjmp / longjmp** (save `$gp`, `$fp`, s-regs).

Everything else (about 400 functions) is compiled C with the toolchain from
section 2. That includes libc (bcopy, memset, str*, printf/prnt, ctype, putchar,
memcpy, bzero, puts), the libapi C wrappers (firstfile, InitPAD/StartPAD,
InitCARD/StartCARD, _card_format), libgpu, libcd, libetc, libspu, libsnd and the
four `Ds*` callback setters at the end. Big `jr $reg` functions (getintr,
SpuSetVoiceAttr, SpuSetCommonAttr, SsSetTickMode, prnt) are switch jump
tables. Their tables now live per object in `asm/nonmatchings/lib/<obj>/jtbl_*.s` (`libsplit.py rodata`); each lib object links its own .rodata in link order.

## 4. Object list

Object starts come from the nop padding after each object's last function.
Each object's .text is padded to 16 bytes, so every object starts at an
address ending in 4 (`addr % 16 == 4`). An object that ends exactly on that
boundary leaves no padding, so a row below can hold several real objects
(for example 0x80051464.. libapi+libcard, 0x80052774.. libpress vlc + libgpu
sys.c + prim helpers, 0x80055F84.. libcd sys, 0x80056594.. libcd bios.c,
0x8005A4D4.. libetc intr.c + libapi stubs). Use the library column and the
function order to split those rows further. "kind": stub = BIOS stub,
asm = hand-written, C = compiled.

| range | lib | kind | n | functions (bold = matched in this study) |
|---|---|---|---|---|
| 800502E0-800502E8 | libsn | asm | 1 | __main |
| 800502E8-800503A4 | libsn | asm | 1 | __SN_ENTRY_POINT |
| 800503A4-800503B4 | libapi | stub | 1 | InitHeap |
| 800503B4-800503C4 | libapi | stub | 1 | _bu_init |
| 800503C4-800503F4 | libapi | stub | 2 | _96_init, _96_remove |
| 800503F4-80050404 | libapi | stub | 1 | OpenEvent |
| 80050404-80050414 | libapi | stub | 1 | TestEvent |
| 80050414-80050424 | libapi | stub | 1 | EnableEvent |
| 80050424-80050434 | libapi | stub | 1 | open |
| 80050434-80050444 | libapi | stub | 1 | lseek |
| 80050444-80050454 | libapi | stub | 1 | read |
| 80050454-80050464 | libapi | stub | 1 | write |
| 80050464-80050474 | libapi | stub | 1 | close |
| 80050474-80050484 | libapi | stub | 1 | nextfile |
| 80050484-80050494 | libapi | stub | 1 | rename |
| 80050494-800504A4 | libapi | stub | 1 | erase |
| 800504A4-80050744 | libapi | C | 2 | firstfile, _firstfile_hook |
| 80050744-80050754 | libapi | stub | 1 | _firstfile |
| 80050754-80050794 | libc | C | 1 | **bcopy** |
| 80050794-80050834 | libc | C | 2 | **memset**, strcmp |
| 80050834-80050884 | libc | C | 1 | strcpy |
| 80050884-800509B4 | libc | C | 3 | strncmp, strncpy, printf |
| 800509B4-80051054 | libc | C | 1 | prnt |
| 80051054-800510C4 | libc | C | 2 | **toupper**, tolower |
| 800510C4-800513B4 | libc | C | 5 | memchr, putchar, func_80051210, func_8005124C, strlen |
| 800513B4-800513F4 | libc | C+stub | 3 | malloc, free, _card_info |
| 800513F4-80051404 | libcard | stub | 1 | _card_load |
| 80051404-80051444 | libcard | C | 1 | _card_clear |
| 80051444-80051454 | libcard | stub | 1 | _card_write |
| 80051454-80051464 | libcard | stub | 1 | _new_card |
| 80051464-80051894 | libapi | C+asm | 15 | InitCARD, StartCARD, StopCARD, EnterCriticalSection, ExitCriticalSection, ChangeClearPad, func_800515A0, PAD_init, InitPAD, StartPAD, StopPAD, _patch_pad_intr, _remove_pad_intr, func_800517E8, func_80051850 |
| 80051894-800518A4 | libapi | stub | 1 | InitPAD2 |
| 800518A4-800518B4 | libapi | stub | 1 | StartPAD2 |
| 800518B4-800518C4 | libapi | stub | 1 | StopPAD2 |
| 800518C4-800518D4 | libapi | stub | 1 | PAD_init2 |
| 800518D4-800518E4 | libapi | stub | 1 | SysEnqIntRP |
| 800518E4-800518F4 | libapi | stub | 1 | SysDeqIntRP |
| 800518F4-80051994 | ? | asm | 3 | func_800518F4, func_80051908, _patch_pad |
| 80051994-800519A4 | libapi | stub | 1 | FlushCache |
| 800519A4-80051A14 | libapi | asm | 1 | _remove_ChgclrPAD |
| 80051A14-80051A24 | libcard | stub | 1 | InitCARD2 |
| 80051A24-80051A34 | libcard | stub | 1 | StartCARD2 |
| 80051A34-80051A44 | libcard | stub | 1 | StopCARD2 |
| 80051A44-80051B20 | ? | asm | 4 | _patch_card_b0, func_80051A88, func_80051AB4, func_80051AF8 |
| 80051B20-80051C64 | libcard | asm | 3 | _patch_card, _patch_card2, _copy_memcard_patch |
| 80051C64-80051CE4 | libcard | asm | 1 | _ExitCard |
| 80051CE4-800520A4 | libcard | C | 1 | _card_format |
| 800520A4-800520E4 | libc | C+stub | 2 | bzero, _card_read |
| 800520E4-800520F4 | libcard | stub | 1 | _card_status |
| 800520F4-80052774 | libpress | C | 16 | DecDCTReset, DecDCTGetEnv, DecDCTPutEnv, DecDCTin, DecDCTout, DecDCTinSync, DecDCToutSync, DecDCTinCallback, DecDCToutCallback, MDEC_reset, MDEC_in, MDEC_out, MDEC_in_sync, MDEC_out_sync, MDEC_status, timeout |
| 80052774-80055A24 | libgpu | C | 58 | DecDCTvlcSize, DecDCTvlc, ResetGraph, SetGraphDebug, SetGraphQueue, GetGraphDebug, DrawSyncCallback, SetDispMask, **DrawSync**, checkRECT, ClearImage, ClearImage2, LoadImage, StoreImage, MoveImage, ClearOTag, ClearOTagR, DrawPrim, DrawOTag, PutDrawEnv, DrawOTagEnv, GetDrawEnv, PutDispEnv, GetDispEnv, GetODE, SetDrawArea, SetDrawOffset, SetDrawEnv2, SetDrawEnv, get_mode, get_cs, get_ce, get_ofs, get_tw, _status, _otc, _clr, _dws, _drs, _ctl, _getctl, _cwb, _cwc, _param, _addque, _addque2, _exeque, _reset, _sync, set_alarm, get_alarm, _version, LoadImage2, StoreImage2, MoveImage2, DrawOTag2, func_800559D4, memset2 |
| 80055A24-80055A34 | libgpu | stub | 1 | GPU_cw |
| 80055A34-80055A74 | libc | C | 1 | memcpy |
| 80055A74-80055B34 | libgpu | C | 1 | SetDefDrawEnv |
| 80055B34-80055B74 | libgpu | C | 1 | **SetDefDispEnv** |
| 80055B74-80055BB4 | libgpu | C | 1 | **GetTPage** |
| 80055BB4-80055BD4 | libgpu | C | 1 | GetClut |
| 80055BD4-80055C14 | libgpu | C | 1 | AddPrim |
| 80055C14-80055C54 | libgpu | C | 1 | AddPrims |
| 80055C54-80055C84 | libgpu | C | 1 | **SetSemiTrans** |
| 80055C84-80055CB4 | libgpu | C | 1 | SetShadeTex |
| 80055CB4-80055CD4 | libgpu | C | 1 | SetPolyFT3 |
| 80055CD4-80055CF4 | libgpu | C | 1 | **SetPolyFT4** |
| 80055CF4-80055D14 | libgpu | C | 1 | SetSprt16 |
| 80055D14-80055D34 | libgpu | C | 1 | SetSprt |
| 80055D34-80055D54 | libgpu | C | 1 | SetTile |
| 80055D54-80055DF4 | libgpu | C | 1 | SetDrawMode |
| 80055DF4-80055E24 | libcd | C | 1 | StSetRing |
| 80055E24-80055F74 | libcd | C | 5 | CdInit, CdReset, _cbsync, _cbready, _cbread |
| 80055F74-80055F84 | libapi | stub | 1 | DeliverEvent |
| 80055F84-80056594 | libcd | C | 21 | CdStatus, CdMode, CdLastCom, CdLastPos, CdReset2, CdFlush, CdSetDebug, CdComstr, CdIntstr, CdSync, CdReady, CdSyncCallback, CdReadyCallback, CdControl, CdControlF, CdControlB, CdMix, CdGetSector, CdGetSector2, CdDataCallback, CdDataSync |
| 80056594-80057D04 | libcd | C | 14 | getintr, CD_sync, CD_ready, CD_cw, CD_vol, CD_flush, CD_initvol, CD_initintr, CD_init, CD_datasync, CD_getsector, CD_getsector2, CD_set_test_parmnum, callback |
| 80057D04-80057D64 | libc | C | 1 | puts |
| 80057D64-800586D4 | libcd | C | 6 | CdSearchFile, _cmp, CD_newmedia, CD_searchdir, CD_cachefile, cd_read |
| 800586D4-800590A4 | libcd | C | 9 | func_800586D4, cb_read, cb_data, cd_read_retry, func_80058C34, CdRead, CdReadSync, CdReadCallback, func_80059088 |
| 800590A4-80059154 | libcd | C | 2 | CdRead2, StCdInterrupt |
| 80059154-80059324 | libcd | C | 4 | StClearRing, StUnSetRing, data_ready_callback, StGetBackloc |
| 80059324-800593B4 | libcd | C | 1 | StSetStream |
| 800593B4-80059464 | libcd | C | 1 | StFreeRing |
| 80059464-800594A4 | libcd | C | 1 | init_ring_status |
| 800594A4-80059564 | libcd | C | 1 | StGetNext |
| 80059564-80059584 | libcd | C | 1 | StSetMask |
| 80059584-8005A204 | libcd | C | 5 | StCdInterrupt2, _memcpy_w, st_dma_check, **CdIntToPos**, CdPosToInt |
| 8005A204-8005A2A4 | libetc | C | 3 | PadInit, **PadRead**, PadStop |
| 8005A2A4-8005A2B4 | libetc | stub | 1 | PAD_dr |
| 8005A2B4-8005A4D4 | libetc | C+stub | 3 | VSync, v_wait, ChangeClearRCnt |
| 8005A4D4-8005ABA4 | libetc | C+stub | 17 | **ResetCallback**, InterruptCallback, DMACallback, VSyncCallback, VSyncCallbacks, StopCallback, RestartCallback, CheckCallback, GetIntrMask, SetIntrMask, startIntr, trapIntr, setIntr, stopIntr, restartIntr, memclr, ReturnFromException |
| 8005ABA4-8005ABB4 | libapi | stub | 1 | ResetEntryInt |
| 8005ABB4-8005ABC4 | libapi | stub | 1 | HookEntryInt |
| 8005ABC4-8005AC44 | libapi | asm | 2 | setjmp, longjmp |
| 8005AC44-8005AD64 | libetc | C | 4 | startIntrVSync, trapIntrVSync, setIntrVSync, memclr_vs |
| 8005AD64-8005B004 | libetc | C | 4 | startIntrDMA, trapIntrDMA, setIntrDMA, memclr_dma |
| 8005B004-8005B034 | libetc | C | 2 | SetVideoMode, GetVideoMode |
| 8005B034-8005B304 | libspu | C | 1 | SpuMalloc |
| 8005B304-8005BE44 | libspu | C | 14 | _spu_init, _spu_writeByIO, _spu_FiDMA, _spu_r_, _spu_t, _spu_write, _spu_read, _spu_FsetRXX, _spu_FsetRXXa, _spu_FgetRXXa, _spu_FsetPCR, _spu_FsetDelayW, _spu_FsetDelayR, _spu_Fw1ts |
| 8005BE44-8005BFA4 | libspu | C | 2 | _SpuInit, SpuStart |
| 8005BFA4-8005BFD4 | libspu | C | 1 | _SpuDataCallback |
| 8005BFD4-8005C354 | libspu | C | 2 | _spu_gcSPU, SpuFree |
| 8005C354-8005C514 | libspu | C | 1 | SpuSetKey |
| 8005C514-8005C634 | libspu | C | 3 | SpuGetKeyStatus, **SpuSetKeyOnWithAttr**, SpuWrite |
| 8005C634-8005C694 | libspu | C | 1 | SpuSetTransferStartAddr |
| 8005C694-8005C744 | libspu | C | 1 | SpuIsTransferCompleted |
| 8005C744-8005CD44 | libspu | C | 1 | SpuSetVoiceAttr |
| 8005CD44-8005D3C4 | libspu | C | 4 | _spu_note2pitch, _spu_pitch2note, SsSeqCalledTbyT, func_8005D1B4 |
| 8005D3C4-8005D464 | ? | C | 1 | func_8005D3C4 |
| 8005D464-8005D494 | ? | C | 1 | func_8005D464 |
| 8005D494-8005DB84 | ? | C | 3 | func_8005D494, func_8005D590, func_8005D7D4 |
| 8005DB84-8005DC34 | libsnd | C | 1 | _SsGetSeqData |
| 8005DC34-8005DD34 | ? | C | 1 | func_8005DC34 |
| 8005DD34-8005DF64 | libsnd | C | 4 | func_8005DD34, _SsSndClose, **SsSeqClose**, SsSepClose |
| 8005DF64-8005E124 | libsnd | C | 3 | SsSepSetCrescendo, SsSeqSetCrescendo, func_8005E080 |
| 8005E124-8005E204 | libsnd | C | 2 | _SsInit, SsInit |
| 8005E204-8005E3C4 | libspu | C | 2 | SpuInit, SpuClearReverbWorkArea |
| 8005E3C4-8005E4E4 | libspu | C | 2 | _SpuIsInAllocateArea, _SpuIsInAllocateArea_ |
| 8005E4E4-8005E774 | libsnd | C | 1 | SsSeqOpen |
| 8005E774-8005E7F4 | libsnd | C | 1 | _SsContBankChange |
| 8005E7F4-8005EB74 | libsnd | C | 1 | _SsContDataEntry |
| 8005EB74-8005EC44 | libsnd | C | 1 | _SsContMainVol |
| 8005EC44-8005ED14 | libsnd | C | 1 | _SsContPanpot |
| 8005ED14-8005EE04 | libsnd | C | 1 | _SsContExpression |
| 8005EE04-8005EEB4 | libsnd | C | 1 | _SsContDamper |
| 8005EEB4-8005EF44 | libsnd | C | 1 | _SsContExternal |
| 8005EF44-8005F184 | libsnd | C | 2 | _SsContNrpn1, _SsContNrpn2 |
| 8005F184-8005F1F4 | libsnd | C | 1 | _SsContRpn1 |
| 8005F1F4-8005F264 | libsnd | C | 1 | _SsContRpn2 |
| 8005F264-8005F324 | libsnd | C | 1 | _SsContResetAll |
| 8005F324-8005F3B4 | libsnd | C | 1 | _SsSetNrpnVabAttr0 |
| 8005F3B4-8005F474 | libsnd | C | 1 | _SsSetNrpnVabAttr1 |
| 8005F474-8005F504 | libsnd | C | 1 | _SsSetNrpnVabAttr2 |
| 8005F504-8005F594 | libsnd | C | 1 | _SsSetNrpnVabAttr3 |
| 8005F594-8005F804 | libsnd | C | 4 | _SsSetNrpnVabAttr4, _SsUtResolveADSR, _SsUtBuildADSR, _SsSetNrpnVabAttr5 |
| 8005F804-8005F8B4 | libsnd | C | 1 | _SsSetNrpnVabAttr6 |
| 8005F8B4-8005F964 | libsnd | C | 1 | _SsSetNrpnVabAttr7 |
| 8005F964-8005FAD4 | libsnd | C | 2 | _SsSetNrpnVabAttr8, _SsSetNrpnVabAttr9 |
| 8005FAD4-8005FC34 | libsnd | C | 2 | _SsSetNrpnVabAttr10, _SsSetNrpnVabAttr11 |
| 8005FC34-8005FD14 | libsnd | C | 1 | _SsSetNrpnVabAttr12 |
| 8005FD14-8005FDB4 | libsnd | C | 1 | _SsSetNrpnVabAttr13 |
| 8005FDB4-8005FE54 | libsnd | C | 1 | _SsSetNrpnVabAttr14 |
| 8005FE54-8005FE84 | libsnd | C | 1 | _SsSetNrpnVabAttr15 |
| 8005FE84-8005FEB4 | libsnd | C | 1 | _SsSetNrpnVabAttr16 |
| 8005FEB4-8005FEE4 | libsnd | C | 1 | _SsSetNrpnVabAttr17 |
| 8005FEE4-8005FF14 | libsnd | C | 1 | _SsSetNrpnVabAttr18 |
| 8005FF14-8005FF44 | libsnd | C | 1 | _SsSetNrpnVabAttr19 |
| 8005FF44-80060224 | libsnd | C | 2 | _SsSetPitchBend, _SsSetControlChange |
| 80060224-800603F4 | libsnd | C | 1 | _SsGetMetaEvent |
| 800603F4-800604D4 | libsnd | C | 1 | _SsNoteOn |
| 800604D4-80060544 | libsnd | C | 1 | _SsSetProgramChange |
| 80060544-80060894 | libsnd | C | 1 | _SsInitSoundSeq |
| 80060894-80060914 | libsnd | C | 2 | SsSeqPlay, SsSepPlay |
| 80060914-80060A34 | libsnd | C | 1 | _SsSeqPlay |
| 80060A34-80060E74 | libsnd | C | 2 | SsSetSerialAttr, SpuSetCommonAttr |
| 80060E74-80060F54 | libsnd | C | 2 | SsSetMVol, SsSetRVol |
| 80060F54-80060FD4 | libspu | C | 1 | SpuSetReverbDepth |
| 80060FD4-800612E4 | libsnd | C | 5 | _SsStart, SsStart, SsStart2, _SsTrapIntrVSync, _SsSeqCalledTbyT_vsync |
| 800612E4-80061454 | ? | C | 5 | func_800612E4, func_80061380, func_800613B8, func_800613E8, func_8006141C |
| 80061454-80061634 | libsnd | C | 3 | _SsSndStop, SsSeqStop, SsSepStop |
| 80061634-80061744 | libsnd | C | 1 | SsSetSerialVol |
| 80061744-80061964 | libsnd | C | 1 | SsSetTableSize |
| 80061964-80061AB4 | libsnd | C | 1 | SsSetTickMode |
| 80061AB4-80061C74 | libsnd | C | 4 | SsSepSetVol, SsSeqSetVol, func_80061BAC, SsSepGetVol |
| 80061C74-80061E94 | ? | C | 1 | func_80061C74 |
| 80061E94-80062014 | libsnd | C | 2 | _SsSndCrescendo, func_80061F04 |
| 80062014-80062254 | libsnd | C | 1 | SsUtGetVagAtr |
| 80062254-80062294 | libsnd | C | 1 | SsUtSetReverbDelay |
| 80062294-80062774 | libspu | C | 1 | SpuSetReverbModeParam |
| 80062774-80062CD4 | libspu | C | 2 | _spu_setReverbAttr, SsUtSetReverbDepth |
| 80062CD4-80062D84 | libsnd | C | 2 | SsUtSetReverbType, SsUtGetReverbType |
| 80062D84-80062E54 | libspu | C | 1 | SpuSetReverb |
| 80062E54-80062E94 | libsnd | C | 1 | SsUtSetReverbFeedback |
| 80062E94-800630A4 | libsnd | C | 3 | SsUtReverbOff, SsUtReverbOn, SsUtSetVagAtr |
| 800630A4-800630B4 | ? | C | 1 | func_800630A4 |
| 800630B4-80063594 | ? | C | 2 | func_800630B4, _SsVmFlush |
| 80063594-800635C4 | libspu | C | 1 | SpuSetNoiseVoice |
| 800635C4-80063884 | libspu | C | 1 | _SpuSetAnyVoice |
| 80063884-800638B4 | libspu | C | 1 | SpuGetNoiseVoice |
| 800638B4-80063914 | libspu | C | 2 | _SpuGetAnyVoice, SpuSetReverbVoice |
| 80063914-80063944 | libspu | C | 1 | SpuGetReverbVoice |
| 80063944-80063964 | libspu | C | 1 | SpuGetVoiceEnvelope |
| 80063964-80063D14 | libsnd | C | 2 | _SsVmInit, _SsVmInitMalloc |
| 80063D14-80064504 | libsnd | C | 7 | _spu_setInTransfer, _spu_getInTransfer, _SsVmKeyOn, _SsVmKeyOff, SsVoKeyOn, SsVoKeyOff, func_800644F0 |
| 80064504-80064944 | ? | C | 2 | func_80064504, func_80064774 |
| 80064944-80064B24 | ? | C | 3 | func_80064944, func_80064990, func_800649F8 |
| 80064B24-80065094 | ? | C | 1 | func_80064B24 |
| 80065094-800650E4 | ? | C | 1 | func_80065094 |
| 800650E4-80065124 | ? | C | 1 | func_800650E4 |
| 80065124-800656B4 | ? | C | 2 | func_80065124, func_800651E4 |
| 800656B4-80065984 | ? | C | 2 | func_800656B4, _SsVmPitchBend |
| 80065984-800662E4 | ? | C | 10 | func_80065984, func_800659F4, func_80065A44, func_80065AB4, _SsVmSetSeqVol, _SsVmGetSeqVol, func_800660D4, func_8006611C, func_80066164, func_80066214 |
| 800662E4-80066A24 | libsnd | C | 4 | func_800662E4, _SsVmVSetUp, SsSetReservedVoice, SsVabClose |
| 80066A24-80066E84 | libsnd | C | 4 | **SsVabOpenHead**, SsVabOpenHeadSticky, _SsVabDummy, _SsVabOpenHeadWithMode |
| 80066E84-80067014 | libsnd | C | 1 | SsVabTransBodyPartly |
| 80067014-800670D4 | libspu | C | 2 | **SpuSetTransferMode**, SpuWritePartly |
| 800670D4-80067104 | libsnd | C | 1 | SsVabTransCompleted |
| 80067104-80067164 | libds? | C | 4 | DsSyncCallback, DsReadyCallback, DsStartReadySystemCallback, DsDataCallback |

`?` = no name yet. These are almost all libsnd internals (sequencer and
voice manager) by position and callers.

## 5. Plan to match the libraries in source form

1. **Second toolchain profile** (tools/buildcfg.py, by whoever owns tools/):
   `LIB_CC1 = tools/gcc-2.7.2/cc1`,
   `LIB_FLAGS = -quiet -O2 -G0 -mgas -mips1 -mcpu=3000 -g0 -w` (no -fno-builtin, see section 2),
   maspsx `-G0`, `as -O2 -G0`. Select it by path (e.g. everything under
   `src/lib/`). fdiff/nmdiff/promote need a `--lib` switch (or path detection)
   and the trailing-nop rule from section 2. maspsx already handles 2.7.2's
   output (its `li $2,0x00000001 # 1` comment style is harmless). Check that
   the `label_load_nops` rule still holds for library code. The tests here
   found no conflict.
2. **Split `asm/lib/text.s` into per-object files** using the table above
   (`asm/lib/<lib>/<addr>.s`), with the same split for `asm/lib/rodata.s`:
   each object's strings and jump tables in address order. Keep the build
   byte-identical before decompiling anything. Objects are 16-byte padded
   relative to 4 mod 16 while `.main` uses `SUBALIGN(4)`. So either keep the
   padding nops at the end of each object's file, or put
   `. = ((. + 11) & ~15) + 4;` between objects in the linker script.
   Explicit nops are simpler and match how `funcs.txt` counts sizes.
3. **Library data**: with `-G0` every library global is `.data`/`.bss`
   (absolute). Write C globals as `extern` (as the game TUs do) until the
   data/bss split is done per object. Library rodata at 0x80010AAC.. comes
   after the game rodata, so a library object's `.rodata` must link into
   that region in object order (same mechanism as `ref/tu_layout.txt`).
4. **Asm objects** (section 3) stay `.s`. The BIOS stubs could come from one
   macro (`BIOS_STUB name, 0xA0, 0x39`), but byte-identical splat asm is fine.
5. **Order of work** (smallest and best understood first):
   - libgpu prim helpers (SetDefDrawEnv .. SetDrawMode, 14 one-function
     objects; 4 already match), GetVideoMode/SetVideoMode, the libspu small
     objects, the `_SsSetNrpnVabAttr*` and `_SsCont*` family (about 30 small
     libsnd objects), libetc pad/vsync/intr wrappers, libpress.
   - libcd sys (CdStatus..CdDataSync), CdIntToPos/PosToInt (one already
     matches), libc (bcopy/memset/toupper match; strlen needs another source
     form), libapi C wrappers.
   - Large ones last: libgpu sys.c (PutDispEnv, _exeque, _addque2), libcd
     bios.c (getintr, CD_cw, CD_sync/ready), CdSearchFile/CD_newmedia,
     streaming (StCdInterrupt2), SpuSetVoiceAttr, SpuSetCommonAttr,
     SpuSetReverbModeParam, prnt, the `_SsVm*` voice manager, `_SsVabOpenHeadWithMode`.
6. **Sources to start from**: the PsyQ headers (libgpu.h, libcd.h, libspu.h,
   libsnd.h, libetc.h) give the struct layouts. Other PSX decomp projects
   have published C for many PsyQ 3.x/4.x library objects (libsnd, libspu,
   libcd, libgpu, libetc). Check them first, but expect version differences:
   those are often 3.x objects built with older compilers. The debug strings
   in `asm/lib/rodata.s` give the libgpu/libcd function order and printf
   formats.
7. **Verification shortcut**: fdiff can already test a library function in
   a scratch file with `--cc1 tools/gcc-2.7.2/cc1 --flags=...`, but its
   assembler step is fixed to `-O1`. Add an assembler option (the scratch
   copy `myfdiff.py` in this study adds `--asopt`).

Open questions:
- Exact SDK release (4.2 vs 4.3); needs the real .LIB files.
- `CdControl` / `CdControlF` / `CdControlB` return-value idiom (see section 2).
- Whether any library object was built with different flags (e.g. `-O3` or
  `-fno-...`). The 15 matches cover libgpu, libcd, libspu, libsnd, libetc and
  libc. libpress, libapi C and libcard are untested.

## cc1 patch
The library cc1 is GCC 2.7.2.3 plus `tools/patches/gcc-2.7.2.3-cse-addrcost.patch`.
The patch backports GCC 2.8's ADDRESS_COST guard in cse `find_best_addr`.
Without it, cse folds `base+off` back to `sym+off`, so the original's
`lui/addiu base; lw off(base)` global accesses cannot be reproduced.
With the patch, every previously matched function still matches and 11 more now match,
so the SN cc1psx used for these libraries evidently carried this change.

Three more GCC 2.8 backports are applied (tools/patches/gcc-2.7.2.3-*.patch):
- expr-postinc: a post-increment of a memory value keeps a copy of the old value.
- combine-refcount: try_combine clears REG_N_REFS of a dead intermediate register. This removes the spurious 8-16 byte frames.
- reorg-deadregs: 2.8.1 find_dead_or_set_registers, so delay slots can be filled from branch targets.
- combine-nonzero: set_nonzero_bits_and_sign_copies without the reg_n_sets>1 / reg_basic_block<0 checks (as in 2.8.1), so separate lh/lhu loads survive. Neutral on every existing match, and 5 libgpu functions need it.
- reorg-ujump: unconditional jumps may fill their delay slot from the jump target (2.8.1 reorg).
- cse-notregcost: 2.8.1 cse cost for a truncating subreg of a register.
- combine-extraction: 2.8.1 make_extraction (plus null checks in callers); keeps `(short_x & 0xFF00) >> 8` as andi+sra.
- extendmem: 2.8.1 lets a zero/sign-extend read straight from memory (optabs.c emit_unop_insn, expr.c NOP_EXPR without copy_to_reg). Needed by func_80052C68, no regressions.
- reload-slotalign: 2.8.1 gives reload spill slots natural (4-byte) alignment when inherent size equals total size. Needed by func_8005E7F4, no regressions.
- reorg-spillregs: 2.8.1 reorg treats unused spill registers as dead at labels (reload1.c used_spill_regs, toplev.c max_label_num_after_reload). Needed by func_800651E4, no regressions.
- jump-gotoset: the 2.8.1 jump.c rewrite of `if (c) { x = a; goto l; } x = b;` into `x = a; if (c) goto l; x = b;`, exactly as in 2.8.1 (every jump pass). Matches func_80055FC0, func_8005DB84, func_800576E4, strlen (func_80051374) and func_80065094. func_80055268 and func_8005C514 only needed their natural source forms back: `return (busy && n == 0) ? 1 : n;` and the full `if (keystat) { if (vol) return 1; else return 3; } else { if (vol) return 2; else return 0; }`. (A variant that ran the rewrite only after loop optimization kept the old sources but lost func_800576E4.)
- jump-storeflag: 2.8.1 store-flag condition for `x = a; if (c) x = b;` with one constant zero: the other constant must be a power of two when branches are cheap (STORE_FLAG_VALUE 1). No regressions; func_80057040 45 -> 36, and func_800576E4 needs it (with jump-gotoset).
- mips-calladdr: 2.8.1 call patterns `(call (mem (match_operand "call_insn_operand" "ri")))` instead of a `"m"` operand (mips.md, mips.c call_insn_operand, PREDICATE_CODES). With the address as an operand, local-alloc gets a v0 suggestion for a function-pointer pseudo that dies in a `call_value` (qty_phys_sugg), so `lw $v0,fp; ...; jalr $v0` instead of $v1. Matches func_80052ED8, func_800536A0 drops 59 -> 18, no regressions.
- loop-givbenefit: 2.8.1 combine_givs benefit rule (a DEST_REG giv set once and used by the giv it is combined with counts once), narrowed to givs that are also `replaceable`. CdSync-style `for (i...) result[i] = *reg;` loops then stay indexed (`addu v1,a0,s0` each pass) instead of becoming a pointer. Plain 2.8.1 broke func_8005E454: its DEST_REG giv is used again later in the loop, so it is not replaceable, and the target still reduces it. No regressions; func_80056594 24 -> 15, func_80057040 36 -> 15, func_80051CE4 111 -> 49.
- global-prune: 2.8.1 prune_preferences tests conflicts in both directions (`CONFLICTP (a, b) || CONFLICTP (b, a)`; 2.7.2's conflict matrix is one-sided). Matches func_80061C74 (sep copy in a2, offset in t0), no regressions.
- lreg-equivmove: 2.8.1 local-alloc.c update_equiv_regs (with contains_replace_regs, the static reg_equiv_replacement and the memref_referenced_p REG case). A set-once pseudo with a REG_EQUIV note that is used once outside a loop has its init insn moved down to the use, so a stack argument is loaded where it is used (func_80059ECC: `lw $v0,0x40($sp)` at the end, no $s5). No regressions; func_80056594 15 -> 8 aligned (one `andi 0xFF` short), func_80059ECC 84 -> 73.
- fixup-singleset: 2.8.1 function.c fixup_var_refs_1 tests `single_set (insn)`; 2.7.2.3 passes the pattern, so the test always fails. Needed by func_80050974 (printf), no regressions.
- combine-splitdest: 2.8.1 combine.c find_split_point also tries to split SET_DEST. Needed by func_80064774, no regressions.
- mips-blockmove: 2.8.1 mips.c expand_block_move / block_move_loop build the BLK MEMs with change_address, which keeps MEM_IN_STRUCT_P. func_80059584 15 -> 3 aligned, no regressions.
Found by compiling every remaining lib draft with stock 2.8.1 (`LIB_CC1=tools/gcc-2.8.1/cc1`) and listing the target insns that only 2.8.1 matches (round 8). After these two, the 2.8.1-only matches left are register ties (func_800662E4 t1/t2) or come from drafts whose source shape is still wrong (func_80050974). func_800635C4 matched later with stock patches once its RQ symbol was fixed (see DECOMP_GUIDE).
All 307 matched lib functions need the first four patches. Leaving out any one patch
breaks 13-21 of them, so SN's cc1psx for this SDK evidently carried these changes.
Experiment with another cc1 through the LIB_CC1 env variable (read by tools/buildcfg.py).

## Library ASPSX rules (tools/maspsx.py, -G0 only)
- There is no label nop. The load-delay nop stays before the label.
- There is no nop after an expanded div's mflo/mfhi, even when the next instruction reads the result (8 of 8 sites).
- The first instruction after a `.set noreorder` block is never moved into the delay slot of the following reorder-mode branch (4 of 4 sites).

Per-object flag experiments: `LIBXFLAGS="libcd:-fno-strength-reduce,libcd_80056594.c:..."` (tools/buildcfg.py). With -fno-strength-reduce on libcd bios.c, every match still holds and getintr drops from 24 to 15 diffs, but nothing new matches, so the flag stays off.

### Hand-written assembly: libapi/libc/libcard/other

Also hand-written: the SN startup object (`src/lib/asm/libsn_800502E0.s`: `__main` and
`__SN_ENTRY_POINT`) and the kernel card patches (`src/lib/asm/libcard_80051A44.s`: 7
functions, one object from 0x80051A44 to 0x80051C64).

- func_800503A4 (libapi_800503A4): InitHeap — A0:0x39 stub
- func_800503B4 (libapi_800503B4): _bu_init — A0:0x70 stub
- func_800503C4 (libapi_800503C4): _96_init — A0:0x71 stub followed by two data words (0x7350, 0x450000)
- func_800503DC (libapi_800503C4): _96_remove — A0:0x72 stub
- func_800503F4 (libapi_800503F4): OpenEvent — B0:0x08 stub
- func_80050404 (libapi_80050404): TestEvent — B0:0x0B stub
- func_80050414 (libapi_80050414): EnableEvent — B0:0x0C stub
- func_80050424 (libapi_80050424): open — B0:0x32 stub
- func_80050434 (libapi_80050434): lseek — B0:0x33 stub
- func_80050444 (libapi_80050444): read — B0:0x34 stub
- func_80050454 (libapi_80050454): write — B0:0x35 stub
- func_80050464 (libapi_80050464): close — B0:0x36 stub
- func_80050474 (libapi_80050474): nextfile — B0:0x43 stub
- func_80050484 (libapi_80050484): rename — B0:0x44 stub
- func_80050494 (libapi_80050494): erase — B0:0x45 stub
- func_80050744 (libapi_80050744): _firstfile — B0:0x42 stub
- func_80051564 (libapi_80051464): EnterCriticalSection — li a0,1; syscall wrapper
- func_80051574 (libapi_80051464): ExitCriticalSection — li a0,2; syscall wrapper
- func_80051584 (libapi_80051464): ChangeClearPad — B0:0x5B stub, plus a second entry at 0x80051594 that stores a0 to D_8006BDE8
- func_80051894 (libapi_80051894): InitPAD2 — B0:0x12 stub
- func_800518A4 (libapi_800518A4): StartPAD2 — B0:0x13 stub
- func_800518B4 (libapi_800518B4): StopPAD2 — B0:0x14 stub
- func_800518C4 (libapi_800518C4): PAD_init2 — B0:0x15 stub
- func_800518D4 (libapi_800518D4): SysEnqIntRP — C0:0x02 stub
- func_800518E4 (libapi_800518E4): SysDeqIntRP — C0:0x03 stub
- func_80051994 (libapi_80051994): FlushCache — A0:0x44 stub
- func_800519A4 (libapi_800519A4): _remove_ChgclrPAD — BIOS patcher: saves ra in a global, B0:0x57 (GetB0Table) through jalr t2, addi, clears 9 kernel words
- func_80055F74 (libapi_80055F74): DeliverEvent — B0:0x07 stub
- func_8005ABA4 (libapi_8005ABA4): ResetEntryInt — B0:0x18 stub
- func_8005ABB4 (libapi_8005ABB4): HookEntryInt — B0:0x19 stub
- func_8005ABC4 (libapi_8005ABC4): setjmp — register-save block (ra, gp, sp, fp, s0-s7)
- func_8005AC00 (libapi_8005ABC4): longjmp — register-restore block
- func_800513B4 (libc_800513B4): malloc — A0:0x33 stub
- func_800513C0 (libc_800513B4): free, calloc, realloc — three stubs in one symbol: A0:0x34, A0:0x37 (0x800513CC), A0:0x38 (0x800513D8)
- func_800513E4 (libc_800513B4): _card_info — A0:0xAB stub
- func_800520D4 (libc_800520A4): _card_read — B0:0x4F stub
- func_800513F4 (libcard_800513F4): _card_load — A0:0xAC stub
- func_80051444 (libcard_80051444): _card_write — B0:0x4E stub
- func_80051454 (libcard_80051454): _new_card — B0:0x50 stub
- func_80051A14 (libcard_80051A14): InitCARD2 — B0:0x4A stub
- func_80051A24 (libcard_80051A24): StartCARD2 — B0:0x4B stub
- func_80051A34 (libcard_80051A34): StopCARD2 — B0:0x4C stub
- func_80051C64 (libcard_80051C64): _ExitCard — BIOS patcher: saves ra in a global, B0:0x56 (GetC0Table) through jalr t2, copies code words from its own text into the kernel
- func_800520E4 (libcard_800520E4): _card_status — B0:0x5C stub
- func_8005A2A4 (libetc_8005A2A4): PAD_dr — B0:0x16 stub
- func_8005A4C4 (libetc_8005A2B4): ChangeClearRCnt — C0:0x0A stub
- func_8005AB94 (libetc_8005A4D4): ReturnFromException — B0:0x17 stub
- func_80052774 (libgpu_80052774): DecDCTvlcSize — uses at as a temp and trapping addi, no compiler conventions
- func_800527A4 (libgpu_80052774): DecDCTvlc — hand-optimised decoder: at as a temp, trapping add/addi/sub, shared state block, jumps into the loop middle (not GCC output as section 3 says)
- func_80055A24 (libgpu_80055A24): GPU_cw — A0:0x49 stub
- func_8005E3C4 (libspu_8005E3C4): WaitEvent — B0:0x0A stub
- func_800518F4 (unk_800518F4): pad hook trampoline — jumps through a saved kernel pointer (jtbl_800B76B0) in t1
- func_80051908 (unk_800518F4): pad hook trampoline — jumps through a saved kernel pointer (jtbl_800B76B4) in t1
- func_8005191C (unk_800518F4): _patch_pad — BIOS patcher: saves ra in a global, B0:0x57 (GetB0Table) through jalr t2, addi, clears 11 kernel words
