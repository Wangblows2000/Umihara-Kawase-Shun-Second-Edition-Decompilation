# _remove_ChgclrPAD: clears 9 words in the kernel's ChangeClearPad handler
glabel _remove_ChgclrPAD
    .set at
    sw      $ra, _remove_ChgclrPAD_ra         # no stack frame: $ra goes to a global
    .set noat
    jal     EnterCriticalSection           # EnterCriticalSection
     nop
    bios_jal BIOS_B0, 0x57          # GetB0Table
    li      $t2, 9
    lw      $v0, 0x5B * 4($v0)      # ChangeClearPad handler
    nop
    addi    $v1, $v0, 0x62C
.Lchgclr_clear:
    sw      $zero, 0($v1)
    addiu   $v1, $v1, 4
    addiu   $t2, $t2, -1
    bnez    $t2, .Lchgclr_clear
     nop
    jal     FlushCache           # FlushCache
     nop
    jal     ExitCriticalSection           # ExitCriticalSection
     nop
    lw      $ra, _remove_ChgclrPAD_ra
    nop
    jr      $ra
     nop
endlabel _remove_ChgclrPAD
