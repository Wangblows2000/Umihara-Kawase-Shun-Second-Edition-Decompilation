# jmp_buf layout
.set JB_PC, 0x00
.set JB_SP, 0x04
.set JB_FP, 0x08
.set JB_S0, 0x0C
.set JB_GP, 0x2C

# int setjmp(jmp_buf buf)
glabel func_8005ABC4
    sw      $ra, JB_PC($a0)
    sw      $gp, JB_GP($a0)
    sw      $sp, JB_SP($a0)
    sw      $fp, JB_FP($a0)
    sw      $s0, JB_S0 + 0x00($a0)
    sw      $s1, JB_S0 + 0x04($a0)
    sw      $s2, JB_S0 + 0x08($a0)
    sw      $s3, JB_S0 + 0x0C($a0)
    sw      $s4, JB_S0 + 0x10($a0)
    sw      $s5, JB_S0 + 0x14($a0)
    sw      $s6, JB_S0 + 0x18($a0)
    sw      $s7, JB_S0 + 0x1C($a0)
    addu    $v0, $zero, $zero
    jr      $ra
     nop
endlabel func_8005ABC4

# void longjmp(jmp_buf buf, int val)
glabel func_8005AC00
    lw      $ra, JB_PC($a0)
    lw      $gp, JB_GP($a0)
    lw      $sp, JB_SP($a0)
    lw      $fp, JB_FP($a0)
    lw      $s0, JB_S0 + 0x00($a0)
    lw      $s1, JB_S0 + 0x04($a0)
    lw      $s2, JB_S0 + 0x08($a0)
    lw      $s3, JB_S0 + 0x0C($a0)
    lw      $s4, JB_S0 + 0x10($a0)
    lw      $s5, JB_S0 + 0x14($a0)
    lw      $s6, JB_S0 + 0x18($a0)
    lw      $s7, JB_S0 + 0x1C($a0)
    addu    $v0, $a1, $zero
    jr      $ra
     nop
endlabel func_8005AC00
