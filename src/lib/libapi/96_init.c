/* libapi _96_init, _96_remove: start and end of the CD-ROM driver of the kernel */

#include "lib.h"

HANDWRITTEN_ASM(_96_init);

BIOS_CALL(_96_remove, BIOS_A0, 0x72);
