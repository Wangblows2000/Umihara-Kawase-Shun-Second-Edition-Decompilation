# Kernel memory card patches (libcard patch.obj). $ra is kept in _patch_card_ra:
# none of these routines has a stack frame.
#
# _copy_memcard_patch puts card_resident at 0xDF80 in kernel RAM. _patch_card
# and _patch_card2 then write the two small hooks (card_hook1, card_hook2)
# into the kernel's card code, which reach the resident part from there.

.set CARD_RESIDENT, 0xDF80          # kernel RAM, address of the copied code
.set CARD_RESUME, 0xDFFC            # kernel address to resume at after hook 1
.set KSEG1, 0xA0000000              # uncached mirror

# _patch_card_b0: clears one instruction of the kernel's card driver
glabel _patch_card_b0
    .set at
    sw      $ra, _patch_card_ra
    .set noat
    bios_jal BIOS_B0, 0x57          # GetB0Table
    li      $t2, 9                  # not used
    lw      $v0, 0x5B * 4($v0)      # ChangeClearPad handler
    nop
    addi    $v1, $v0, 0x1988
    jal     FlushCache           # FlushCache
     sw     $zero, 0($v1)
    lw      $ra, _patch_card_ra
    nop
    jr      $ra
     nop
endlabel _patch_card_b0

# Resident part 1 (runs at 0xDF80): start the SIO transfer with $v0 | 0x12 in
# the control register ($v1 = SIO base), then wait a little
glabel _card_resident1
    lhu     $t7, 0xA($v1)
    lui     $t0, 0
    or      $t8, $t7, $v0
    ori     $t9, $t8, 0x12
    sh      $t9, 0xA($v1)
    li      $t0, 40
.Lcard_delay:
    addiu   $t0, $t0, -1
    bnez    $t0, .Lcard_delay
     nop
    jr      $ra
     nop
endlabel _card_resident1

# Resident part 2 (runs at 0xDFAC): with the card interrupt (bit 7) enabled in
# I_MASK, wait until /ACK is high again, then resume the kernel routine
glabel _card_resident2
    lw      $v0, 0x1074($v1)        # I_MASK
    nop
    andi    $v0, $v0, 0x80
    beqz    $v0, .Lcard_done
     nop
.Lcard_ack:
    lw      $v0, 0x1044($v1)        # JOY_STAT
    nop
    andi    $v0, $v0, 0x80
    bnez    $v0, .Lcard_ack
     nop
    lw      $v0, CARD_RESUME
    nop
    jr      $v0
     nop
.Lcard_done:
    jr      $ra
     nop
endlabel _card_resident2

# The two hooks that are copied over kernel code, 5 instructions each
glabel _card_hooks
card_hook1:
    lui     $v0, %hi(KSEG1 + CARD_RESIDENT + 0x2C)
    addiu   $v0, $v0, %lo(KSEG1 + CARD_RESIDENT + 0x2C)
    jr      $v0
     nop
    nop
card_hook2:
    lui     $t0, %hi(KSEG1 + CARD_RESIDENT)
    addiu   $t0, $t0, %lo(KSEG1 + CARD_RESIDENT)
    jalr    $t0
     nop
endlabel _card_hooks
    nop

# _patch_card: writes card_hook1 into the kernel exception handler's card
# code. The target address is rebuilt from the lui/addiu pair that the kernel
# keeps at handler + 0x70; the address after the hook is saved for part 2.
glabel _patch_card
    .set at
    sw      $ra, _patch_card_ra
    .set noat
    jal     EnterCriticalSection           # EnterCriticalSection
     nop
    bios_jal BIOS_B0, 0x56          # GetC0Table
    lw      $v0, 6 * 4($v0)         # exception handler
    nop
    lw      $v1, 0x70($v0)          # lui: high half
    nop
    andi    $t1, $v1, 0xFFFF
    sll     $t1, $t1, 16
    lw      $v1, 0x74($v0)          # addiu: low half
    nop
    andi    $t2, $v1, 0xFFFF
    addu    $v1, $t1, $t2
    addiu   $v0, $v1, 0x28
    la      $t2, card_hook1
    la      $t1, card_hook2
.Lcopy_hook1:
    lw      $v1, 0($t2)
    nop
    sw      $v1, 0($v0)
    addiu   $t2, $t2, 4
    bne     $t2, $t1, .Lcopy_hook1
     addiu  $v0, $v0, 4
    lui     $at, %hi(CARD_RESUME)
    jal     FlushCache           # FlushCache
     sw     $v0, %lo(CARD_RESUME)($at)
    lw      $ra, _patch_card_ra
    nop
    jr      $ra
     nop
endlabel _patch_card

# _patch_card2: writes card_hook2 into the kernel's pad/card driver
glabel _patch_card2
    .set at
    sw      $ra, _patch_card_ra
    .set noat
    jal     EnterCriticalSection           # EnterCriticalSection
     nop
    bios_jal BIOS_B0, 0x57          # GetB0Table
    lw      $v0, 0x5B * 4($v0)      # ChangeClearPad handler
    nop
    lw      $v1, 0x9C8($v0)
    la      $t2, card_hook2
    la      $t1, _patch_card
.Lcopy_hook2:
    lw      $t0, 0($t2)
    nop
    sw      $t0, 0x9C8($v0)
    addiu   $t2, $t2, 4
    bne     $t2, $t1, .Lcopy_hook2
     addiu  $v0, $v0, 4
    jal     FlushCache           # FlushCache
     nop
    lw      $ra, _patch_card_ra
    nop
    jr      $ra
     nop
endlabel _patch_card2

# _copy_memcard_patch: copies both resident parts to kernel RAM
glabel _copy_memcard_patch
    ori     $v0, $zero, CARD_RESIDENT
    la      $t2, _card_resident1
    la      $t1, _card_hooks
.Lcopy_resident:
    lw      $v1, 0($t2)
    nop
    sw      $v1, 0($v0)
    addiu   $t2, $t2, 4
    bne     $t2, $t1, .Lcopy_resident
     addiu  $v0, $v0, 4
    jr      $ra
     nop
endlabel _copy_memcard_patch
