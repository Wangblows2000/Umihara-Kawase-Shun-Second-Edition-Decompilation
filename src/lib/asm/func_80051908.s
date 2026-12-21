# Enters the kernel pad driver through the pointer that _patch_pad saved
# (second entry point, kernel handler + 0x894)
glabel func_80051908
    lw      $t1, jtbl_800B76B4
    nop
    jr      $t1
     nop
endlabel func_80051908
