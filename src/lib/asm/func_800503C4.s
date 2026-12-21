# _96_init: A0:0x71, followed by the PsyQ library tag ("Ps", library, version)
glabel func_800503C4
    bios_jump BIOS_A0, 0x71
    nop
    .word   0x00007350
    .word   0x00450000
endlabel func_800503C4
