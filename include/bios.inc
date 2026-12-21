# PS1 kernel call helpers for the hand-written PsyQ objects (src/lib/asm).
.ifndef _BIOS_INC_GUARD
.internal _BIOS_INC_GUARD
.set _BIOS_INC_GUARD, 1

# Kernel call tables: jump to the table address with the call number in $t1.
.set BIOS_A0, 0xA0
.set BIOS_B0, 0xB0
.set BIOS_C0, 0xC0

# Body of a kernel call stub. The kernel returns straight to the caller.
.macro bios_jump table, number
    li      $t2, \table
    jr      $t2
     li     $t1, \number
.endm

# A whole stub function.
.macro bios_call name, table, number
glabel \name
    bios_jump \table, \number
endlabel \name
.endm

# Call the kernel from inside a routine (result in $v0).
.macro bios_jal table, number
    li      $t1, \number
    li      $t2, \table
    jalr    $t2
     nop
.endm

.endif
