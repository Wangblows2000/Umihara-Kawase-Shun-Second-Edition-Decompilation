/* libapi lseek: moves the file pointer */

#include "lib.h"

BIOS_CALL(lseek, BIOS_B0, 0x33);
