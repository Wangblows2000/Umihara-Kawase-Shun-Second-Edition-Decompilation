# int EnterCriticalSection(void): returns 1 if interrupts were enabled
glabel EnterCriticalSection
    li      $a0, 1
    syscall
    jr      $ra
     nop
endlabel EnterCriticalSection
