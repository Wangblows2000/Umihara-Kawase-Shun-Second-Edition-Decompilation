/* libapi _bu_init: initializes the memory card ("bu") file system driver */

#include "lib.h"

BIOS_CALL(_bu_init, BIOS_A0, 0x70);
