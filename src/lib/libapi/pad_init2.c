/* libapi PAD_init2: the kernel's PAD_init, called by the library function PAD_init */

#include "lib.h"

BIOS_CALL(PAD_init2, BIOS_B0, 0x15);
