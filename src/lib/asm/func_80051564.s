# int EnterCriticalSection(void): returns 1 if interrupts were enabled
glabel func_80051564
    li      $a0, 1
    syscall
    jr      $ra
     nop
endlabel func_80051564
