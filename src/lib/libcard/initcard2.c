/* libcard InitCARD2: the kernel's InitCARD, called by the library function InitCARD */

#include "lib.h"

BIOS_CALL(InitCARD2, BIOS_B0, 0x4A);
