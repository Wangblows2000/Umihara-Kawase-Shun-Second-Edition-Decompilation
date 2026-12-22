#include "lib.h"

extern u_long *StRingAddr; /* ring (8 words per sector header) */

/* init_ring_status */
void init_ring_status(int start, u_long n)
{
    u_long i = 0;
    u_long *p;

    if (n != 0) {
        do {
            p = StRingAddr + (i + start) * 8;
            *p = 0;
        } while (++i < n);
    }
}
