/* libapi OpenEvent: opens an event (class, spec, mode, handler) and returns its descriptor */

#include "lib.h"

BIOS_CALL(OpenEvent, BIOS_B0, 0x08);
