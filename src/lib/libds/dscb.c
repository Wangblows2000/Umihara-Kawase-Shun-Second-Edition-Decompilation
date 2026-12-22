/* libds dscb.c: callback functions of libds; all return the old one. DsSyncCallback and
   DsStartCallback are not used in this program. */

#include "lib.h"
#include "psyq/libds.h"
#include "psyq/libetc.h"

/* the functions; arrays, because the code needs their addresses in a register */
extern void (*DS_cbsync[])();
extern void (*DS_cbready[])();
extern void (*DS_cbstart[])();

void *DsSyncCallback(void (*func)())
{
    void (*old)() = DS_cbsync[0];

    DS_cbsync[0] = func;
    return old;
}

void *DsReadyCallback(void (*func)())
{
    void (*old)() = DS_cbready[0];

    DS_cbready[0] = func;
    return old;
}

void *DsStartCallback(void (*func)())
{
    void (*old)() = DS_cbstart[0];

    DS_cbstart[0] = func;
    return old;
}

/* end of a DMA transfer from the CD */
void *DsDataCallback(void (*func)())
{
    return DMACallback(DMA_CDROM, func);
}
