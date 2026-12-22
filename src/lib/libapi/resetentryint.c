/* libapi ResetEntryInt: restores the default exit of the exception handler */

#include "lib.h"

BIOS_CALL(ResetEntryInt, BIOS_B0, 0x18);
