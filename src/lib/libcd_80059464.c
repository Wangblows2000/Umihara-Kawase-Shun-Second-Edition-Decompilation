#include "lib.h"

extern u_long *D_800B9338; /* ring (8 words per sector header) */

/* init_ring_status */
void func_80059464(int start, u_long n)
{
    u_long i = 0;
    u_long *p;

    if (n != 0) {
        do {
            p = D_800B9338 + (i + start) * 8;
            *p = 0;
        } while (++i < n);
    }
}
