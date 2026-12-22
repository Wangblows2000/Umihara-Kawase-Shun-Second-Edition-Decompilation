/* libcard StopCARD2: the kernel's StopCARD, called by the library function StopCARD */

#include "lib.h"

BIOS_CALL(StopCARD2, BIOS_B0, 0x4C);
