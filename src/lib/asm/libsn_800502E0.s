.include "macro.inc"

.set noat
.set noreorder

.section .text, "ax"

# __main: called at the start of main; nothing to do without C++ constructors
glabel __main
    jr      $ra
     nop
endlabel __main

# __SN_ENTRY_POINT (SN Systems startup code): clears .bss, sets up the stack,
# the heap and $gp, then calls main

.set BSS_END, 0x800BCB20            # first free byte after .bss

glabel __SN_ENTRY_POINT
    la      $v0, D_8007F308         # start of .bss
    lui     $v1, %hi(BSS_END)
    addiu   $v1, $v1, %lo(BSS_END)
.Lclear_bss:
    sw      $zero, 0($v0)
    addiu   $v0, $v0, 4
    sltu    $at, $v0, $v1
    bnez    $at, .Lclear_bss
     nop
    li      $v0, 4                  # patched by the linker / debug stub: index
    nop                             # into the RAM size table below
    nop
    nop
    nop
    la      $a0, .Lram_size
    addu    $a0, $a0, $v0
    lw      $v0, 0($a0)
    lui     $t0, 0x8000             # KSEG0
    or      $sp, $v0, $t0           # stack at the top of RAM
    lui     $a0, %hi(BSS_END)
    addiu   $a0, $a0, %lo(BSS_END)
    sll     $a0, $a0, 3             # strip the segment bits
    srl     $a0, $a0, 3
    lw      $v1, D_8007F228         # stack size (_stacksize)
    nop
    subu    $a1, $v0, $v1
    subu    $a1, $a1, $a0           # heap size
    or      $a0, $a0, $t0           # heap start
    .set at
    sw      $ra, D_8007F628
    .set noat
    la      $gp, _gp
    addu    $fp, $sp, $zero
    jal     InitHeap           # InitHeap(start + 4, size)
     addi   $a0, $a0, 4
    lw      $ra, D_8007F628
    nop
    jal     func_8001172C           # main
     nop
    break   0, 1                    # main must not return
.Lram_size:
    .word   0x200000, 0x200000, 0x200000, 0x200000
endlabel __SN_ENTRY_POINT
