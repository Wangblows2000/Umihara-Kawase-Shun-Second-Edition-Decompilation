# Enters the kernel pad driver through the pointer that _patch_pad saved
# (first entry point, kernel handler + 0x884)
glabel func_800518F4
    lw      $t1, jtbl_800B76B0
    nop
    jr      $t1
     nop
endlabel func_800518F4
