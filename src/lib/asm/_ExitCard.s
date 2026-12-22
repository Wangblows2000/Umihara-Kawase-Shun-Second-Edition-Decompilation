# _ExitCard: overwrites three instructions of the kernel exception handler's
# card code with nops
glabel _ExitCard
    .set at
    sw      $ra, _ExitCard_ra         # no stack frame: $ra goes to a global
    .set noat
    jal     EnterCriticalSection           # EnterCriticalSection
     nop
    bios_jal BIOS_B0, 0x56          # GetC0Table
    lw      $v0, 6 * 4($v0)         # exception handler
    la      $t2, .Lexit_nops
    la      $t1, .Lexit_nops_end
.Lexit_copy:
    lw      $v1, 0($t2)
    nop
    sw      $v1, 0x70($v0)
    addiu   $t2, $t2, 4
    bne     $t2, $t1, .Lexit_copy
     addiu  $v0, $v0, 4
    jal     FlushCache           # FlushCache
     nop
    jal     ExitCriticalSection           # ExitCriticalSection
     nop
    lw      $ra, _ExitCard_ra
    nop
    jr      $ra
     nop
.Lexit_nops:
    nop
    nop
    nop
.Lexit_nops_end:
endlabel _ExitCard
