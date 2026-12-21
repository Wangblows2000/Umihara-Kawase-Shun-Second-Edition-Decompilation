#ifndef INCLUDE_ASM_H
#define INCLUDE_ASM_H

#if !defined(M2CTX) && !defined(PERMUTER)

#ifndef INCLUDE_ASM
#define INCLUDE_ASM(FOLDER, NAME) \
    __asm__( \
        ".section .text\n" \
        "    .set noat\n" \
        "    .set noreorder\n" \
        "    .include \"" FOLDER "/" #NAME ".s\"\n" \
        "    .set reorder\n" \
        "    .set at\n" \
    )
#endif
#ifndef INCLUDE_RODATA
#define INCLUDE_RODATA(FOLDER, NAME) \
    __asm__( \
        ".section .rodata\n" \
        "    .include \"" FOLDER "/" #NAME ".s\"\n" \
        ".section .text" \
    )
#endif

/* Functions that were hand-written assembly in the original PsyQ libraries.
 * Their sources live in src/lib/asm; BIOS_CALL is a plain kernel call stub. */
#define HANDWRITTEN_ASM(NAME) \
    __asm__(".include \"include/bios.inc\"\n"); \
    INCLUDE_ASM("src/lib/asm", NAME)
#define BIOS_CALL(NAME, TABLE, NUMBER) \
    __asm__( \
        ".include \"include/bios.inc\"\n" \
        ".section .text\n" \
        "    .set noreorder\n" \
        "    bios_call " #NAME ", " #TABLE ", " #NUMBER "\n" \
        "    .set reorder\n" \
    )

#if INCLUDE_ASM_USE_MACRO_INC
__asm__(".include \"include/macro.inc\"\n");
#else
__asm__(".include \"include/labels.inc\"\n");
#endif

#else

#ifndef INCLUDE_ASM
#define INCLUDE_ASM(FOLDER, NAME)
#endif
#ifndef INCLUDE_RODATA
#define INCLUDE_RODATA(FOLDER, NAME)
#endif
#define HANDWRITTEN_ASM(NAME)
#define BIOS_CALL(NAME, TABLE, NUMBER)

#endif /* !defined(M2CTX) && !defined(PERMUTER) */

#endif /* INCLUDE_ASM_H */
