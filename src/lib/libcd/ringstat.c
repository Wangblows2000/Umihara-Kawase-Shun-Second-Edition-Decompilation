/* libcd streaming: init_ring_status */

#include "lib.h"
#include "libcd/libcd_int.h"

/* marks n headers of the ring from index start on as free */
void init_ring_status(int start, u_long n)
{
    u_long i = 0;
    u_long *p;

    if (n != 0) {
        do {
            p = (u_long *)&StRingAddr[i + start];
            *p = StFREE;
        } while (++i < n);
    }
}
