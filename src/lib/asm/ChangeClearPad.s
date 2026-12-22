# ChangeClearPad(int val): B0:0x5B. The second entry, 0x10 bytes in, has no
# symbol in the library; it only stores its argument in _pad_active.
glabel ChangeClearPad
    bios_jump BIOS_B0, 0x5B
    nop
    lui     $at, %hi(_pad_active)
    jr      $ra
     sw     $a0, %lo(_pad_active)($at)
endlabel ChangeClearPad
