#include "lib.h"

BIOS_CALL(func_800513B4, BIOS_A0, 0x33); /* malloc */

HANDWRITTEN_ASM(func_800513C0);

BIOS_CALL(func_800513E4, BIOS_A0, 0xAB); /* _card_info */
