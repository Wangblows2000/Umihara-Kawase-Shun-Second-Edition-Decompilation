# _patch_pad: finds the kernel pad handler through the B0 table (entry 0x5B),
# saves its two inner entry points for func_800518F4 / func_80051908 and
# clears 11 words of it. Called with interrupts left disabled.
glabel func_8005191C
    .set at
    sw      $ra, D_800B76A8         # no stack frame: $ra goes to a global
    .set noat
    jal     EnterCriticalSection           # EnterCriticalSection
     nop
    bios_jal BIOS_B0, 0x57          # GetB0Table
    lw      $v0, 0x5B * 4($v0)      # ChangeClearPad handler
    li      $t1, 11
    addi    $v1, $v0, 0x884
    .set at
    sw      $v1, jtbl_800B76B0
    .set noat
    addi    $v1, $v0, 0x894
    .set at
    sw      $v1, jtbl_800B76B4
    .set noat
.Lpad_clear:
    sw      $zero, 0x594($v0)
    addiu   $v0, $v0, 4
    addiu   $t1, $t1, -1
    bnez    $t1, .Lpad_clear
     nop
    jal     FlushCache           # FlushCache
     nop
    lw      $ra, D_800B76A8
    nop
    jr      $ra
     nop
endlabel func_8005191C
