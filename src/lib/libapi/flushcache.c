/* libapi FlushCache: flushes the instruction cache */

#include "lib.h"

BIOS_CALL(FlushCache, BIOS_A0, 0x44);
