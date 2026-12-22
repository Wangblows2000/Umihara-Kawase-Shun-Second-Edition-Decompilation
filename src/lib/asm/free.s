# free, calloc and realloc: three stubs, only the first one has a symbol
glabel free
    bios_jump BIOS_A0, 0x34     # free
    bios_jump BIOS_A0, 0x37     # calloc
    bios_jump BIOS_A0, 0x38     # realloc
endlabel free
