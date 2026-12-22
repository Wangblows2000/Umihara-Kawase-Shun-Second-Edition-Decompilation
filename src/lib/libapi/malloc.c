/* libapi malloc.c: heap of the kernel, and _card_info of libcard */

#include "lib.h"

BIOS_CALL(malloc, BIOS_A0, 0x33);

/* and calloc, realloc */
HANDWRITTEN_ASM(free);

/* starts the check of a memory card; the result is an event */
BIOS_CALL(_card_info, BIOS_A0, 0xAB);
