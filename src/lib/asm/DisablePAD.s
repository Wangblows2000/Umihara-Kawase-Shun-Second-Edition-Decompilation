# Enters the kernel pad driver through the pointer that _patch_pad saved
# (second entry point, kernel handler + 0x894)
glabel DisablePAD
    lw      $t1, _disable_pad_entry
    nop
    jr      $t1
     nop
endlabel DisablePAD
