# Enters the kernel pad driver through the pointer that _patch_pad saved
# (first entry point, kernel handler + 0x884)
glabel EnablePAD
    lw      $t1, _enable_pad_entry
    nop
    jr      $t1
     nop
endlabel EnablePAD
