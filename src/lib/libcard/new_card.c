/* libcard _new_card: allows access to a card whose "changed" flag is set */

#include "lib.h"

BIOS_CALL(_new_card, BIOS_B0, 0x50);
