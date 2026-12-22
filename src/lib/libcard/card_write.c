/* libcard _card_write: starts writing one 128-byte block to a memory card */

#include "lib.h"

BIOS_CALL(_card_write, BIOS_B0, 0x4E);
