/* libapi InitPAD2: the kernel's InitPAD, called by the library function InitPAD */

#include "lib.h"

BIOS_CALL(InitPAD2, BIOS_B0, 0x12);
