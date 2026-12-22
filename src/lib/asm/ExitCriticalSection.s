# void ExitCriticalSection(void)
glabel ExitCriticalSection
    li      $a0, 2
    syscall
    jr      $ra
     nop
endlabel ExitCriticalSection
