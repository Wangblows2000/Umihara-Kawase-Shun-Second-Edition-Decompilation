/* libetc PAD_dr: reads the pad data into the buffer given to PAD_init */

#include "lib.h"

BIOS_CALL(PAD_dr, BIOS_B0, 0x16);
