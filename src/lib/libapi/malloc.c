#include "lib.h"

BIOS_CALL(malloc, BIOS_A0, 0x33); /* malloc */

HANDWRITTEN_ASM(free);

BIOS_CALL(_card_info, BIOS_A0, 0xAB); /* _card_info */
