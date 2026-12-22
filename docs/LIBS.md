# PsyQ libraries

The executable contains 193 objects of the PlayStation SDK (PsyQ), from `0x800502E0` to
`0x80067164`: 415 functions in C and 63 functions that were assembly in the SDK as well. They are
in `src/lib/`, one directory for each library, and `libs.txt` lists the objects in link order (the
libraries are mixed there). The public headers are in `include/psyq/`, the private ones next to the
sources (`libcd_int.h`, `libspu_int.h`, `libsnd_int.h`, `libetc_int.h`, `libc_int.h`).

| library | objects | C functions | assembly | contents |
|---|---|---|---|---|
| libsn | 1 | 0 | 2 | start-up code |
| libapi | 32 | 19 | 38 | kernel calls, controller driver, root counters |
| libc | 10 | 18 | 1 | strings, memory, `printf` |
| libcard | 11 | 2 | 15 | memory card driver |
| libpress | 2 | 16 | 2 | picture decoder (MDEC) and its bitstream decoder |
| libgpu | 16 | 70 | 1 | drawing queue, primitives |
| libcd | 14 | 72 | 0 | CD-ROM driver, files, streaming |
| libetc | 7 | 31 | 3 | interrupt callbacks, `VSync`, controllers |
| libspu | 25 | 50 | 1 | sound processor |
| libsnd | 74 | 133 | 0 | sequencer and voice manager |
| libds | 1 | 4 | 0 | callback functions |

`make progress` gives the totals. Not linked are libgte (the program has no COP2 instruction),
libmath, libcomb, libmcrd and libgs.

Contents

1. [Versions](#1-versions)
2. [Compiler and assembler](#2-compiler-and-assembler)
3. [Compiler patches](#3-compiler-patches)
4. [Assembly functions](#4-assembly-functions)
5. [Object boundaries and names](#5-object-boundaries-and-names)
6. [Objects](#6-objects)

## 1. Versions

What the executable itself says:

| string or tag | object |
|---|---|
| `$Id: sys.c,v 1.140 1998/01/12 07:52:27 noda Exp yos $` | `libgpu/sys` |
| `$Id: bios.c,v 1.86 1997/03/28 07:42:42 makoto Exp yos $` | `libcd/bios` |
| `$Id: intr.c,v 1.75 1997/02/07 09:00:36 makoto Exp $` | `libetc/intr` |
| `Library Programs (c) 1993-1997 Sony Computer Entertainment Inc., All Rights Reserved.` | data section |
| `Ps`, then the halfwords 0, 0 and 0x0045 | `libapi/96_init`, behind `_96_init` |

The newest date is 1998-01-12, so the SDK is from 1998 or later. The tag in `_96_init` is the mark
that PsyQ libraries carry. If its last number is the release, as it seems, the libraries are from
release 4.5. This is not confirmed: it needs a comparison with the original `.LIB` files. The other
libraries have no version strings.

## 2. Compiler and assembler

The C objects are the output of GCC 2.7.2, not of the GCC 2.8.1 of the game, assembled by an ASPSX
that fills delay slots itself:

    cc1     GCC 2.7.2.3 with the patches of section 3
            -quiet -O2 -G0 -mgas -mips1 -mcpu=3000 -g0 -w
    maspsx  -G0
    as      -O2 -G0

How each part shows (the numbers are C functions, of 415, whose own code stays the same or changes):

- *GCC 2.8.1* with the same flags matches 167. It schedules prologue and epilogue
  differently and lays out `if`/`else` in another way (`SetSemiTrans`, `ResetCallback`,
  `SsVabOpenHeadSticky`).
- *GNU as `-O1`*, as for the game, matches 190. The compiler leaves the final `jr $ra` and some
  other branches to the assembler, and ASPSX moved the instruction before them into the slot, even
  the second half of `lui $at; sw %lo(X)($at)` (`SpuSetTransferMode`). GNU as does this with `-O2`.
- *`-msoft-float`*, which the game needs, breaks 26. In `CdControl` for instance the constant
  -1 is kept in `$fp` through the loop, which happens only without the flag.
- *`-fno-builtin`* breaks `CD_cachefile` and `_card_format`: `strcpy` of a literal and `memcpy`
  were expanded in place.
- *`-O3`* breaks 7 functions, because small functions are inlined.
- *`-G0`*: no C function of the libraries uses `$gp`. Only the start-up code, `setjmp` and
  `longjmp` touch it.

The older ASPSX has three rules of its own (`tools/maspsx.py` with `-G0`):

- The `nop` for a load delay stays before a label. ASPSX of the game puts it after the label.
- There is no `nop` after the `mflo` or `mfhi` of an expanded division, even if the next
  instruction reads the result.
- The first instruction after a branch whose slot the compiler filled is never moved into the slot
  of the next branch (`CdRead`, `CdReadBreak`, `_exeque`).

The `.text` and `.rodata` of every object are padded to 16 bytes. The zero words after the last
jump table of `prnt`, `SpuSetVoiceAttr` and `SsSetTickMode` come from this.

For experiments there are the variables `LIB_CC1` (another `cc1`) and `LIBXFLAGS` (extra flags for
single files, `LIBXFLAGS="bios.c:-fno-strength-reduce"`), read by `tools/buildcfg.py`.

## 3. Compiler patches

The compiler of the SDK was not the GNU release of 2.7.2.3. With the unpatched release the code of
113 of the 415 functions is different. The 20 patches in `tools/patches/` remove all of these
differences. `tools/build_gcc.sh` applies them.

Every patch but one is code that GCC 2.8.1 has, moved back to 2.7.2.3 (`loop-givbenefit` is a
narrower version). That is the argument for them: they are no inventions to get a match, but
changes that are known to have been made to this compiler at about that time, and each one was
needed for functions whose source is plain. No single patch can be left out. The table shows how
many functions get different code without it; the total is larger than 113 because functions need
several.

| patch (`gcc-2.7.2.3-*.patch`) | file | what it changes | functions |
|---|---|---|---|
| `cse-addrcost` | cse.c | `find_best_addr` replaces an address only if the new one is cheaper. Without it `base + off` turns back into `sym + off`, and `lui; addiu base; lw off(base)` cannot appear | 51 |
| `combine-refcount` | combine.c | `try_combine` clears the reference count of a register that it made superfluous. Removes empty frames of 8 to 16 bytes | 27 |
| `cse-notregcost` | cse.c | a truncating `subreg` of a register costs as much as the register. Without it `short` and `char` parameters get a second register | 25 |
| `reorg-deadregs` | reorg.c | `find_dead_or_set_registers`: more is known about dead registers at a branch target, so slots can be filled from there | 23 |
| `combine-nonzero` | combine.c | known zero bits are recorded for registers with several assignments too, so separate `lh` and `lhu` survive | 21 |
| `reorg-ujump` | reorg.c | the slot of an unconditional jump may be filled from its target | 11 |
| `expr-postinc` | expr.c | the increment of a value in memory keeps a copy of the old value | 11 |
| `jump-gotoset` | jump.c | `if (c) { x = a; goto l; } x = b;` becomes `x = a; if (c) goto l; x = b;` | 8 |
| `extendmem` | optabs.c, expr.c | a sign or zero extension may read memory directly; keeps a second load that cse would drop (`SetGraphDebug`) | 11 |
| `combine-extraction` | combine.c | `make_extraction` may refuse; keeps `(short_x & 0xFF00) >> 8` as `andi; sra` | 4 |
| `loop-givbenefit` | loop.c | benefit of combined induction variables, so that `result[i] = *reg` in a loop stays indexed. Restricted to variables that can be replaced; the plain code of 2.8.1 breaks `_SpuIsInAllocateArea_` | 4 |
| `jump-storeflag` | jump.c | `x = a; if (c) x = b;` with a zero becomes a flag calculation only if the other constant is a power of two | 4 |
| `reload-slotalign` | reload1.c | a spilled word takes a slot of 4 bytes, not of 8 | 3 |
| `lreg-equivmove` | local-alloc.c | a value that is set once and used once is loaded at its use, for instance a stack argument (`getintr`, `dma_execute`) | 2 |
| `mips-calladdr` | mips.md, mips.c, mips.h | the address of a call is an operand of its own, so a function pointer goes to `$v0` (`checkRECT`, `PutDispEnv`) | 2 |
| `combine-splitdest` | combine.c | `find_split_point` splits the address of a store too (`_SsVmDoAllocate`, `_SsVmKeyOnNow`) | 2 |
| `fixup-singleset` | function.c | a test that could never be true in 2.7.2.3 for variables moved to the stack (`printf`) | 1 |
| `global-prune` | global.c | `prune_preferences` checks conflicts in both directions (`_SsSndTempo`) | 1 |
| `mips-blockmove` | mips.c | block moves keep the mark that the memory is part of a struct (`StCdInterrupt`) | 1 |
| `reorg-spillregs` | reload1.c, toplev.c, reorg.c | unused spill registers are dead at labels (`_SsVmKeyOnNow`) | 1 |

`reorg-spillregs` needs `reorg-deadregs`. `tools/patch_obstack.py` is no change of the compiler: it
lets a modern host compiler read `obstack.h`.

To test a patch, build into another directory and run all functions with that compiler (without
`GCC_WORK` the sources are unpacked in `build/gcc/`; the result always goes to `tools/gcc-2.7.2/`,
so keep a copy of the old `cc1`):

```sh
GCC_WORK=/tmp/gccwork sh tools/build_gcc.sh 2.7.2
LIB_CC1=tools/gcc-2.7.2/cc1 python3 tools/checkc.py src/lib/*/*.c
```

`checkc.py` lists more functions than the table: it also counts those that only moved, because an
earlier function of the file changed its size.

## 4. Assembly functions

63 functions were not compiled. They use registers and instructions that GCC does not, so they
cannot be written in C. `make progress` counts them on their own. Their sources are ours, with
comments and symbolic constants; no disassembly is stored.

*Kernel calls (39 functions).* Most of the functions of libapi and many of libcard only load a
table address and a number and jump to the kernel:

    li $t2,0xB0; jr $t2; li $t1,0x08        # OpenEvent

Each is one line in the C file of its object, `BIOS_CALL(OpenEvent, BIOS_B0, 0x08);`
(`include/include_asm.h`, `include/bios.inc`). The names with a 2 (`InitPAD2`, `InitCARD2`,
`firstfile2`) are the kernel functions behind library functions of the same name without the 2.

| table | functions |
|---|---|
| A0 | `malloc` 0x33, `InitHeap` 0x39, `FlushCache` 0x44, `GPU_cw` 0x49, `_bu_init` 0x70, `_96_remove` 0x72, `_card_info` 0xAB, `_card_load` 0xAC |
| B0 | `DeliverEvent` 0x07, `OpenEvent` 0x08, `TestEvent` 0x0B, `EnableEvent` 0x0C, `InitPAD2` 0x12, `StartPAD2` 0x13, `StopPAD2` 0x14, `PAD_init2` 0x15, `PAD_dr` 0x16, `ReturnFromException` 0x17, `ResetEntryInt` 0x18, `HookEntryInt` 0x19, `open` 0x32, `lseek` 0x33, `read` 0x34, `write` 0x35, `close` 0x36, `firstfile2` 0x42, `nextfile` 0x43, `rename` 0x44, `erase` 0x45, `InitCARD2` 0x4A, `StartCARD2` 0x4B, `StopCARD2` 0x4C, `_card_write` 0x4E, `_card_read` 0x4F, `_new_card` 0x50, `_card_status` 0x5C |
| C0 | `SysEnqIntRP` 0x02, `SysDeqIntRP` 0x03, `ChangeClearRCnt` 0x0A |

*The rest* (24 functions) has a source of its own in `src/lib/asm/`, included with
`HANDWRITTEN_ASM`, or is a whole object (`libsn/snstart.s`, `libpress/vlc.s`; kind `s` in
`libs.txt`):

| function | why it is assembly |
|---|---|
| `__main`, `__SN_ENTRY_POINT` | SN start-up code: clears `.bss`, sets `$sp` and `$gp`, calls `InitHeap` and `main` |
| `_96_init` | kernel call A0:0x71, followed by the library tag |
| `WaitEvent` | kernel call B0:0x0A, padded, because `_SpuIsInAllocateArea` of libspu follows in the same file here |
| `free` | three kernel calls: `free` (A0:0x34), `calloc` (0x37) and `realloc` (0x38). The last two are never called and have no symbol |
| `EnterCriticalSection`, `ExitCriticalSection` | `syscall` |
| `ChangeClearPad` | kernel call B0:0x5B and a second entry that stores its argument in `_pad_active` |
| `EnablePAD`, `DisablePAD` | jump through a saved pointer into the controller driver of the kernel |
| `_patch_pad`, `_remove_ChgclrPAD` | find a kernel routine through the B0 table and clear instructions in it. No stack frame: `$ra` is saved in a global; trapping `addi` |
| `_patch_card_b0`, `_patch_card`, `_patch_card2`, `_copy_memcard_patch`, `_card_resident1`, `_card_resident2`, `_card_hooks` | patches of the memory card driver of the kernel and the code that is copied into kernel memory |
| `_ExitCard` | overwrites instructions of the exception handler of the kernel |
| `setjmp`, `longjmp` | save and restore `$sp`, `$gp`, `$fp`, `$ra`, `$s0` to `$s7` |
| `DecDCTvlcSize`, `DecDCTvlc` | Huffman decoder of libpress, optimized by hand: `$at` as a normal register, trapping `add`, `addi` and `sub`, jumps into the middle of a loop |

## 5. Object boundaries and names

*Boundaries.* The text of each object is padded to 16 bytes, and the first object after the
start-up code begins at an address that ends in 4. So every object starts at an address ending in
4, mostly after padding. An object that fills its last 16 bytes leaves no padding, and then two
objects of the SDK look like one. Some files therefore hold functions of more than one object or
library:

- `libspu/spunote2pitch` ends with `SsSeqCalledTbyT` and `_SsSndCrescendo` of libsnd.
- `libspu/spusetreverbattr` ends with `SsUtSetReverbDepth` of libsnd.
- `libsnd/ssserialattr` ends with `SpuSetCommonAttr` of libspu.
- `libsnd/vm_init` ends with `SpuInitMalloc`, `libsnd/vm_key` begins with the transfer flag
  functions of libspu.
- `libetc/vsync` ends with `ChangeClearRCnt`, `libetc/intr` with `ReturnFromException` (libapi).
- `libspu/isinallocatearea` begins with `WaitEvent` (libapi).
- `libc/memset` holds `strcmp` too, `libc/strncmp` also `strncpy` and `printf`, `libc/memchr` also
  `putchar` and `strlen`, `libc/bzero` also `_card_read` of libcard.
- `libcd/stinterrupt` ends with `CdIntToPos` and `CdPosToInt`.

*Names.* Public functions are identified by the kernel call number, their messages, the tables that
they stand in, the hardware registers that they use and their callers, and by the published headers
of the SDK. The names of static functions are less certain. These are descriptive or taken from
similar versions of the libraries, without proof in the executable: `_firstfile_hook`,
`_patch_pad_intr`, `_remove_pad_intr`, `_pad_intr_handler`, `_pad_intr_check`, the `_patch_card`
family, `_version`, `SetDrawEnv2`, `_memset`, `LoadImage2`, `StoreImage2`, `MoveImage2`,
`DrawOTag2`, `CD_searchdir`, `cd_read_retry`, `st_cd_ready`, `data_ready_callback`,
`init_ring_status`, `mem2mem`, `dma_execute`, `_SsSndSetVolData`, `_SsVmSeKeyOn`, `_SsVmSeKeyOff`,
`DsStartCallback`. File names are those of the SDK objects where they are known (`sys`, `bios`,
`intr`, `s_m_m`), else they come from the main function.

The Ds functions are four setters of callbacks. `StUnSetRing` uses two of them if the CD-ROM is
driven by libds, which is never the case here.

## 6. Objects

In link order. `(asm)` marks assembly functions. Start addresses are in `ref/tu_layout.txt`.

### libsn

| object | functions |
|---|---|
| `snstart` | `__main` (asm), `__SN_ENTRY_POINT` (asm) |

### libapi

`pad` holds the library functions around the drivers of the kernel for controllers and memory
cards: they call the kernel functions with a 2 and patch the kernel. `firstfile` hooks the device
table of the kernel for the time of the call.

| object | functions |
|---|---|
| `initheap` | `InitHeap` (asm) |
| `bu_init` | `_bu_init` (asm) |
| `96_init` | `_96_init` (asm), `_96_remove` (asm) |
| `openevent` | `OpenEvent` (asm) |
| `testevent` | `TestEvent` (asm) |
| `enableevent` | `EnableEvent` (asm) |
| `open` | `open` (asm) |
| `lseek` | `lseek` (asm) |
| `read` | `read` (asm) |
| `write` | `write` (asm) |
| `close` | `close` (asm) |
| `nextfile` | `nextfile` (asm) |
| `rename` | `rename` (asm) |
| `erase` | `erase` (asm) |
| `firstfile` | `firstfile`, `_firstfile_hook` |
| `firstfile2` | `firstfile2` (asm) |
| `malloc` | `malloc` (asm), `free` (asm), `_card_info` (asm) |
| `pad` | `InitCARD`, `StartCARD`, `StopCARD`, `EnterCriticalSection` (asm), `ExitCriticalSection` (asm), `ChangeClearPad` (asm), `_get_pad_active`, `PAD_init`, `InitPAD`, `StartPAD`, `StopPAD`, `_patch_pad_intr`, `_remove_pad_intr`, `_pad_intr_handler`, `_pad_intr_check` |
| `initpad2` | `InitPAD2` (asm) |
| `startpad2` | `StartPAD2` (asm) |
| `stoppad2` | `StopPAD2` (asm) |
| `pad_init2` | `PAD_init2` (asm) |
| `sysenqintrp` | `SysEnqIntRP` (asm) |
| `sysdeqintrp` | `SysDeqIntRP` (asm) |
| `patchpad` | `EnablePAD` (asm), `DisablePAD` (asm), `_patch_pad` (asm) |
| `flushcache` | `FlushCache` (asm) |
| `chgclrpad` | `_remove_ChgclrPAD` (asm) |
| `deliverevent` | `DeliverEvent` (asm) |
| `resetentryint` | `ResetEntryInt` (asm) |
| `hookentryint` | `HookEntryInt` (asm) |
| `setjmp` | `setjmp` (asm), `longjmp` (asm) |
| `counter` | `SetRCnt`, `GetRCnt`, `StartRCnt`, `StopRCnt`, `ResetRCnt` |

### libc

`prnt` is `_doprnt` of 4.3BSD without floating point.

| object | functions |
|---|---|
| `bcopy` | `bcopy` |
| `memset` | `memset`, `strcmp` |
| `strcpy` | `strcpy` |
| `strncmp` | `strncmp`, `strncpy`, `printf` |
| `prnt` | `prnt` |
| `ctype` | `toupper`, `tolower` |
| `memchr` | `memchr`, `putchar`, `_putchar_flush`, `_putchar_nobuf`, `strlen` |
| `bzero` | `bzero`, `_card_read` (asm) |
| `memcpy` | `memcpy` |
| `puts` | `puts` |

### libcard

| object | functions |
|---|---|
| `card_load` | `_card_load` (asm) |
| `card_clear` | `_card_clear` |
| `card_write` | `_card_write` (asm) |
| `new_card` | `_new_card` (asm) |
| `initcard2` | `InitCARD2` (asm) |
| `startcard2` | `StartCARD2` (asm) |
| `stopcard2` | `StopCARD2` (asm) |
| `patch` | `_patch_card_b0` (asm), `_card_resident1` (asm), `_card_resident2` (asm), `_card_hooks` (asm), `_patch_card` (asm), `_patch_card2` (asm), `_copy_memcard_patch` (asm) |
| `exitcard` | `_ExitCard` (asm) |
| `format` | `_card_format` |
| `card_status` | `_card_status` (asm) |

### libpress

`vlc` turns a bitstream into the codes that `DecDCTin` sends to the MDEC.

| object | functions |
|---|---|
| `libpress` | `DecDCTReset`, `DecDCTGetEnv`, `DecDCTPutEnv`, `DecDCTin`, `DecDCTout`, `DecDCTinSync`, `DecDCToutSync`, `DecDCTinCallback`, `DecDCToutCallback`, `MDEC_reset`, `MDEC_in`, `MDEC_out`, `MDEC_in_sync`, `MDEC_out_sync`, `MDEC_status`, `timeout` |
| `vlc` | `DecDCTvlcSize` (asm), `DecDCTvlc` (asm) |

### libgpu

`sys` is the driver. Its functions with a leading `_` are called through the table `gpu_jtb`. The
drawing requests wait in a queue (`_addque2`, `_exeque`) for the DMA. The other objects set up
single structures and primitives.

| object | functions |
|---|---|
| `sys` | `ResetGraph`, `SetGraphDebug`, `SetGraphQueue`, `GetGraphDebug`, `DrawSyncCallback`, `SetDispMask`, `DrawSync`, `checkRECT`, `ClearImage`, `ClearImage2`, `LoadImage`, `StoreImage`, `MoveImage`, `ClearOTag`, `ClearOTagR`, `DrawPrim`, `DrawOTag`, `PutDrawEnv`, `DrawOTagEnv`, `GetDrawEnv`, `PutDispEnv`, `GetDispEnv`, `GetODE`, `SetDrawArea`, `SetDrawOffset`, `SetDrawEnv2`, `SetDrawEnv`, `get_mode`, `get_cs`, `get_ce`, `get_ofs`, `get_tw`, `_status`, `_otc`, `_clr`, `_dws`, `_drs`, `_ctl`, `_getctl`, `_cwb`, `_cwc`, `_param`, `_addque`, `_addque2`, `_exeque`, `_reset`, `_sync`, `set_alarm`, `get_alarm`, `_version`, `LoadImage2`, `StoreImage2`, `MoveImage2`, `DrawOTag2`, `_image2_callback`, `_memset` |
| `gpu_cw` | `GPU_cw` (asm) |
| `setdefdrawenv` | `SetDefDrawEnv` |
| `setdefdispenv` | `SetDefDispEnv` |
| `gettpage` | `GetTPage` |
| `getclut` | `GetClut` |
| `addprim` | `AddPrim` |
| `addprims` | `AddPrims` |
| `setsemitrans` | `SetSemiTrans` |
| `setshadetex` | `SetShadeTex` |
| `setpolyft3` | `SetPolyFT3` |
| `setpolyft4` | `SetPolyFT4` |
| `setsprt16` | `SetSprt16` |
| `setsprt` | `SetSprt` |
| `settile` | `SetTile` |
| `setdrawmode` | `SetDrawMode` |

### libcd

`bios` talks to the controller, `sys` holds the public functions around it, `cdread` reads sectors
in the background, `iso9660` finds files. The `st*` objects, `ringstat` and `cdread2` are the
streaming library with its ring buffer.

| object | functions |
|---|---|
| `stsetring` | `StSetRing` |
| `event` | `CdInit`, `cdinit_reset`, `def_cbsync`, `def_cbready`, `def_cbread` |
| `sys` | `CdStatus`, `CdMode`, `CdLastCom`, `CdLastPos`, `CdReset`, `CdFlush`, `CdSetDebug`, `CdComstr`, `CdIntstr`, `CdSync`, `CdReady`, `CdSyncCallback`, `CdReadyCallback`, `CdControl`, `CdControlF`, `CdControlB`, `CdMix`, `CdGetSector`, `CdGetSector2`, `CdDataCallback`, `CdDataSync` |
| `bios` | `getintr`, `CD_sync`, `CD_ready`, `CD_cw`, `CD_vol`, `CD_flush`, `CD_initvol`, `CD_initintr`, `CD_init`, `CD_datasync`, `CD_getsector`, `CD_getsector2`, `CD_set_test_parmnum`, `callback` |
| `iso9660` | `CdSearchFile`, `_cmp`, `CD_newmedia`, `CD_searchdir`, `CD_cachefile`, `cd_read` |
| `cdread` | `cb_pause`, `cb_read`, `cb_data`, `cd_read_retry`, `CdReadBreak`, `CdRead`, `CdReadSync`, `CdReadCallback`, `CdReadMode` |
| `cdread2` | `CdRead2`, `st_cd_ready` |
| `stclearring` | `StClearRing`, `StUnSetRing`, `data_ready_callback`, `StGetBackloc` |
| `stsetstream` | `StSetStream` |
| `stfreering` | `StFreeRing` |
| `ringstat` | `init_ring_status` |
| `stgetnext` | `StGetNext` |
| `stsetmask` | `StSetMask` |
| `stinterrupt` | `StCdInterrupt`, `mem2mem`, `dma_execute`, `CdIntToPos`, `CdPosToInt` |

### libetc

`intr` distributes interrupts to the callbacks, `intr_vb` and `intr_dma` handle the vertical blank
and the DMA channels.

| object | functions |
|---|---|
| `pad` | `PadInit`, `PadRead`, `PadStop` |
| `pad_dr` | `PAD_dr` (asm) |
| `vsync` | `VSync`, `v_wait`, `ChangeClearRCnt` (asm) |
| `intr` | `ResetCallback`, `InterruptCallback`, `DMACallback`, `VSyncCallback`, `VSyncCallbacks`, `StopCallback`, `RestartCallback`, `CheckCallback`, `GetIntrMask`, `SetIntrMask`, `startIntr`, `trapIntr`, `setIntr`, `stopIntr`, `restartIntr`, `memclr`, `ReturnFromException` (asm) |
| `intr_vb` | `startIntrVSync`, `trapIntrVSync`, `setIntrVSync`, `memclr_vsync` |
| `intr_dma` | `startIntrDMA`, `trapIntrDMA`, `setIntrDMA`, `memclr_dma` |
| `videomode` | `SetVideoMode`, `GetVideoMode` |

### libspu

`spu` resets the sound processor, moves data to and from its memory and sets registers. `s_m_m` and
`s_m_f` manage the sound memory.

| object | functions |
|---|---|
| `s_m_m` | `SpuMalloc` |
| `spu` | `_spu_init`, `_spu_writeByIO`, `_spu_FiDMA`, `_spu_Fr_`, `_spu_t`, `_spu_Fw`, `_spu_Fr`, `_spu_FsetRXX`, `_spu_FsetRXXa`, `_spu_FgetRXXa`, `_spu_FsetPCR`, `_spu_FsetDelayW`, `_spu_FsetDelayR`, `_spu_Fw1ts` |
| `s_i` | `_SpuInit`, `SpuStart` |
| `s_dcb` | `_SpuDataCallback` |
| `s_m_f` | `_spu_gcSPU`, `SpuFree` |
| `spusetkey` | `SpuSetKey` |
| `spugetkeystatus` | `SpuGetKeyStatus`, `SpuSetKeyOnWithAttr`, `SpuWrite` |
| `spusettransferstartaddr` | `SpuSetTransferStartAddr` |
| `spuistransfercompleted` | `SpuIsTransferCompleted` |
| `spusetvoiceattr` | `SpuSetVoiceAttr` |
| `spunote2pitch` | `_spu_note2pitch`, `_spu_pitch2note`, `SsSeqCalledTbyT`, `_SsSndCrescendo` |
| `spuinit` | `SpuInit`, `SpuClearReverbWorkArea` |
| `isinallocatearea` | `WaitEvent` (asm), `_SpuIsInAllocateArea`, `_SpuIsInAllocateArea_` |
| `spusetreverbdepth` | `SpuSetReverbDepth` |
| `spusetreverbmodeparam` | `SpuSetReverbModeParam` |
| `spusetreverbattr` | `_spu_setReverbAttr`, `SsUtSetReverbDepth` |
| `spusetreverb` | `SpuSetReverb` |
| `spusetnoisevoice` | `SpuSetNoiseVoice` |
| `spusetanyvoice` | `_SpuSetAnyVoice` |
| `spugetnoisevoice` | `SpuGetNoiseVoice` |
| `spugetanyvoice` | `_SpuGetAnyVoice`, `SpuSetReverbVoice` |
| `spugetreverbvoice` | `SpuGetReverbVoice` |
| `spugetvoiceenvelope` | `SpuGetVoiceEnvelope` |
| `spusetnoiseclock` | `SpuSetNoiseClock` |
| `spusettransfermode` | `SpuSetTransferMode`, `SpuWritePartly` |

### libsnd

The `cont*` objects handle control changes of a sequence, the `nrpnvab*` objects the NRPN
attributes of a tone, `midi*` the other events, `snd*` the state of a sequence in each tick. The
`vm_*` objects are the voice manager. `nrpnvab10` and `nrpnvab12` to `nrpnvab14` contain a bug of
the library: the envelope of the tone is written back from a variable that was not or only partly
set.

| object | functions |
|---|---|
| `sndpause` | `_SsSndPause` |
| `sndplay` | `_SsSndPlay` |
| `midiread` | `_SsSeqPlay`, `_SsSeqGetEof`, `_SsGetSeqData` |
| `readdelta` | `_SsReadDeltaValue` |
| `sndnextsep` | `_SsSndNextSep` |
| `sndreplay` | `_SsSndReplay`, `_SsClose`, `SsSeqClose`, `SsSepClose` |
| `sscrescendo` | `_SsSndSetCrescendo`, `SsSeqSetCrescendo`, `SsSepSetCrescendo` |
| `ssinit` | `_SsInit`, `SsInit` |
| `seqopen` | `SsSeqOpen` |
| `contbankchange` | `_SsContBankChange` |
| `contdataentry` | `_SsContDataEntry` |
| `contmainvol` | `_SsContMainVol` |
| `contpanpot` | `_SsContPanpot` |
| `contexpression` | `_SsContExpression` |
| `contdamper` | `_SsContDamper` |
| `contexternal` | `_SsContExternal` |
| `contnrpn` | `_SsContNrpn1`, `_SsContNrpn2` |
| `contrpn1` | `_SsContRpn1` |
| `contrpn2` | `_SsContRpn2` |
| `contresetall` | `_SsContResetAll` |
| `nrpnvab0` | `_SsSetNrpnVabAttr0` |
| `nrpnvab1` | `_SsSetNrpnVabAttr1` |
| `nrpnvab2` | `_SsSetNrpnVabAttr2` |
| `nrpnvab3` | `_SsSetNrpnVabAttr3` |
| `nrpnvab4` | `_SsSetNrpnVabAttr4`, `_SsUtResolveADSR`, `_SsUtBuildADSR`, `_SsSetNrpnVabAttr5` |
| `nrpnvab6` | `_SsSetNrpnVabAttr6` |
| `nrpnvab7` | `_SsSetNrpnVabAttr7` |
| `nrpnvab8` | `_SsSetNrpnVabAttr8`, `_SsSetNrpnVabAttr9` |
| `nrpnvab10` | `_SsSetNrpnVabAttr10`, `_SsSetNrpnVabAttr11` |
| `nrpnvab12` | `_SsSetNrpnVabAttr12` |
| `nrpnvab13` | `_SsSetNrpnVabAttr13` |
| `nrpnvab14` | `_SsSetNrpnVabAttr14` |
| `nrpnvab15` | `_SsSetNrpnVabAttr15` |
| `nrpnvab16` | `_SsSetNrpnVabAttr16` |
| `nrpnvab17` | `_SsSetNrpnVabAttr17` |
| `nrpnvab18` | `_SsSetNrpnVabAttr18` |
| `nrpnvab19` | `_SsSetNrpnVabAttr19` |
| `midipitchbend` | `_SsSetPitchBend`, `_SsSetControlChange` |
| `midimetaevent` | `_SsGetMetaEvent` |
| `midinoteon` | `_SsNoteOn` |
| `midiprogramchange` | `_SsSetProgramChange` |
| `seqinit` | `_SsInitSoundSeq` |
| `seqplay` | `SsSeqPlay`, `SsSepPlay` |
| `seqsetplay` | `_SsSeqSetPlay` |
| `ssserialattr` | `SsSetSerialAttr`, `SpuSetCommonAttr` |
| `ssmvol` | `SsSetMVol`, `SsSetRVol` |
| `ssstart` | `_SsStart`, `SsStart`, `SsStart2`, `_SsTrapIntrVSync`, `_SsSeqCalledTbyT_1per2` |
| `seqstop` | `_SsSndStop`, `SsSeqStop`, `SsSepStop` |
| `ssserialvol` | `SsSetSerialVol` |
| `sstablesize` | `SsSetTableSize` |
| `sstickmode` | `SsSetTickMode` |
| `ssvol` | `_SsSndSetVol`, `SsSeqSetVol`, `SsSepSetVol`, `SsSeqGetVol` |
| `sndtempo` | `_SsSndTempo` |
| `sndsetvoldata` | `_SsSndSetVolData`, `SsUtGetProgAtr` |
| `ssutgetvagatr` | `SsUtGetVagAtr` |
| `ssutsetreverbdelay` | `SsUtSetReverbDelay` |
| `ssutsetreverbtype` | `SsUtSetReverbType`, `SsUtGetReverbType` |
| `ssutsetreverbfeedback` | `SsUtSetReverbFeedback` |
| `ssutreverb` | `SsUtReverbOff`, `SsUtReverbOn`, `SsUtSetVagAtr` |
| `vm_damperoff` | `_SsVmDamperOff` |
| `vm_flush` | `_SsVmDamperOn`, `_SsVmFlush` |
| `vm_init` | `_SsVmInit`, `SpuInitMalloc` |
| `vm_key` | `_spu_setInTransfer`, `_spu_getInTransfer`, `_SsVmKeyOn`, `_SsVmKeyOff`, `_SsVmSeKeyOn`, `_SsVmSeKeyOff`, `_SsVmKeyDummy` |
| `vm_alloc` | `_SsVmAlloc`, `_SsVmDoAllocate` |
| `vm_pitch` | `note2pitch`, `note2pitch2`, `SsPitchFromNote` |
| `vm_noiseon` | `vmNoiseOn` |
| `vm_noiseoff` | `vmNoiseOff` |
| `vm_keynow` | `_SsVmKeyOffNow`, `_SsVmKeyOnNow` |
| `vm_pitchbend` | `_SsVmPBVoice`, `_SsVmPitchBend` |
| `vm_progvol` | `_SsVmSetProgVol`, `_SsVmGetProgVol`, `_SsVmSetProgPan`, `_SsVmGetProgPan`, `_SsVmSetSeqVol`, `_SsVmGetSeqVol`, `_SsVmGetSeqLVol`, `_SsVmGetSeqRVol`, `_SsVmSeqKeyOff`, `_SsVmSelectToneAndVag` |
| `vm_setvol` | `_SsVmSetVol`, `_SsVmVSetUp`, `SsSetReservedVoice`, `SsVabClose` |
| `vab_open` | `SsVabOpenHeadSticky`, `SsVabFakeHead`, `_SsVabDummy`, `_SsVabOpenHeadWithMode` |
| `ssvabtransbodypartly` | `SsVabTransBodyPartly` |
| `ssvabtranscompleted` | `SsVabTransCompleted` |

### libds

| object | functions |
|---|---|
| `dscb` | `DsSyncCallback`, `DsReadyCallback`, `DsStartCallback`, `DsDataCallback` |
