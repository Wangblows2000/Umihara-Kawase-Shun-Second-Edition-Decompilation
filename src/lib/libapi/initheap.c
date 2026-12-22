/* libapi InitHeap: gives the kernel heap its start address and size */

#include "lib.h"

BIOS_CALL(InitHeap, BIOS_A0, 0x39);
