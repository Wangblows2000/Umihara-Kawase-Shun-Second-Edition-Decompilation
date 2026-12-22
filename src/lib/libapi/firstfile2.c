/* libapi firstfile2: the kernel's firstfile, called by the firstfile wrapper */

#include "lib.h"

BIOS_CALL(firstfile2, BIOS_B0, 0x42);
