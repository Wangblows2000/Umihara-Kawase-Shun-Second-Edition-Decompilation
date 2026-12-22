#include "lib.h"

extern u_long *StRingAddr; /* ring buffer address */
extern u_long StRingSize;  /* ring buffer size */

extern void StClearRing(void); /* StClearRing */

/* StSetRing */
void StSetRing(u_long *ring_addr, u_long ring_size)
{
    StRingAddr = ring_addr;
    StRingSize = ring_size;
    StClearRing();
}
