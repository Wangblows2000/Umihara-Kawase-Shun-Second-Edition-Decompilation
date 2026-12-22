# _96_init: A0:0x71, followed by the PsyQ library tag ("Ps", library, version)
glabel _96_init
    bios_jump BIOS_A0, 0x71
    nop
    .word   0x00007350
    .word   0x00450000
endlabel _96_init
