/* libapi StartPAD2: the kernel's StartPAD, called by the library function StartPAD */

#include "lib.h"

BIOS_CALL(StartPAD2, BIOS_B0, 0x13);
