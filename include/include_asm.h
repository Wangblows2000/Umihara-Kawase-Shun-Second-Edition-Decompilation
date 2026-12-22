#ifndef INCLUDE_ASM_H
#define INCLUDE_ASM_H

/* Functions that were hand-written assembly in the original PsyQ libraries.
 * HANDWRITTEN_ASM takes in src/lib/asm/<NAME>.s; BIOS_CALL is a plain kernel call stub. */
#define HANDWRITTEN_ASM(NAME) \
    __asm__( \
        ".include \"include/bios.inc\"\n" \
        ".section .text\n" \
        "    .set noat\n" \
        "    .set noreorder\n" \
        "    .include \"src/lib/asm/" #NAME ".s\"\n" \
        "    .set reorder\n" \
        "    .set at\n" \
    )
#define BIOS_CALL(NAME, TABLE, NUMBER) \
    __asm__( \
        ".include \"include/bios.inc\"\n" \
        ".section .text\n" \
        "    .set noreorder\n" \
        "    bios_call " #NAME ", " #TABLE ", " #NUMBER "\n" \
        "    .set reorder\n" \
    )

__asm__(".include \"include/macro.inc\"\n");

#endif /* INCLUDE_ASM_H */
