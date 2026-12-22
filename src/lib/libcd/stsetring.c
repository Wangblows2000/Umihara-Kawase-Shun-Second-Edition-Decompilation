/* libcd streaming: StSetRing */

#include "lib.h"
#include "libcd/libcd_int.h"

/* ring_size in sectors */
void StSetRing(u_long *ring_addr, u_long ring_size)
{
    StRingAddr = (StHEADER *)ring_addr;
    StRingSize = ring_size;
    StClearRing();
}
