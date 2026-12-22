/* libcard StartCARD2: the kernel's StartCARD, called by the library function StartCARD */

#include "lib.h"

BIOS_CALL(StartCARD2, BIOS_B0, 0x4B);
