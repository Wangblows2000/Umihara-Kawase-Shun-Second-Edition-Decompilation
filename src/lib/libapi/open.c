/* libapi open: opens a file on a kernel device */

#include "lib.h"

BIOS_CALL(open, BIOS_B0, 0x32);
