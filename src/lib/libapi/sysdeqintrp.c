/* libapi SysDeqIntRP: takes an entry out of a kernel interrupt queue */

#include "lib.h"

BIOS_CALL(SysDeqIntRP, BIOS_C0, 0x03);
