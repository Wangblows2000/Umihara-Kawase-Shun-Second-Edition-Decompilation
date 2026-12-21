# void ExitCriticalSection(void)
glabel func_80051574
    li      $a0, 2
    syscall
    jr      $ra
     nop
endlabel func_80051574
