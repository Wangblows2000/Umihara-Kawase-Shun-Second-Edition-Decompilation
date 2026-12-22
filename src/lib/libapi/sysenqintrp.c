/* libapi SysEnqIntRP: puts an entry into a kernel interrupt queue */

#include "lib.h"

BIOS_CALL(SysEnqIntRP, BIOS_C0, 0x02);
