#include "lib.h"

extern u_long *D_800B9338; /* ring buffer address */
extern u_long D_800B933C;  /* ring buffer size */

extern void func_80059154(void); /* StClearRing */

/* StSetRing */
void func_80055DF4(u_long *ring_addr, u_long ring_size)
{
    D_800B9338 = ring_addr;
    D_800B933C = ring_size;
    func_80059154();
}
