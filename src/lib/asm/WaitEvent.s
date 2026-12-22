# long WaitEvent(long event): B0:0x0A, padded because _SpuIsInAllocateArea
# follows in the same translation unit here
glabel WaitEvent
    bios_jump BIOS_B0, 0x0A
    nop
endlabel WaitEvent
