/* libapi HookEntryInt: sets the jump buffer used at the exit of the exception handler */

#include "lib.h"

BIOS_CALL(HookEntryInt, BIOS_B0, 0x19);
