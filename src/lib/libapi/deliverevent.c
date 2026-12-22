/* libapi DeliverEvent: marks matching events as occurred or calls their handlers */

#include "lib.h"

BIOS_CALL(DeliverEvent, BIOS_B0, 0x07);
