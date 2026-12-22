# ChangeClearPad(int val): B0:0x5B. The second entry, 0x10 bytes in, has no
# symbol in the library; it only stores its argument in D_8006BDE8.
glabel ChangeClearPad
    bios_jump BIOS_B0, 0x5B
    nop
    lui     $at, %hi(D_8006BDE8)
    jr      $ra
     sw     $a0, %lo(D_8006BDE8)($at)
endlabel ChangeClearPad
