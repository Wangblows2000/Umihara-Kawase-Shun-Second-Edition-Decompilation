/* libapi TestEvent: returns 1 and clears the event if it has occurred, else 0 */

#include "lib.h"

BIOS_CALL(TestEvent, BIOS_B0, 0x0B);
