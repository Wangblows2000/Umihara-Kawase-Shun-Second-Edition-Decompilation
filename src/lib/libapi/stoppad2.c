/* libapi StopPAD2: the kernel's StopPAD, called by the library function StopPAD */

#include "lib.h"

BIOS_CALL(StopPAD2, BIOS_B0, 0x14);
