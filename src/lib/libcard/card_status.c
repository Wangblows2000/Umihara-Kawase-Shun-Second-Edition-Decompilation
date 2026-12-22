/* libcard _card_status: returns the status of a card slot (bit 0: ready) */

#include "lib.h"

BIOS_CALL(_card_status, BIOS_B0, 0x5C);
