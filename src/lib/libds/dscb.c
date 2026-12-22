#include "lib.h"

extern void (*DS_cbsync[])();

/* DsSyncCallback */
void *DsSyncCallback(void (*func)())
{
    void (*old)() = DS_cbsync[0];
    DS_cbsync[0] = func;
    return old;
}

extern void (*DS_cbready[])();

/* DsReadyCallback */
void *DsReadyCallback(void (*func)())
{
    void (*old)() = DS_cbready[0];
    DS_cbready[0] = func;
    return old;
}

extern void (*DS_cbstart[])();

/* DsStartReadySystemCallback */
void *DsStartCallback(void (*func)())
{
    void (*old)() = DS_cbstart[0];
    DS_cbstart[0] = func;
    return old;
}

void *DMACallback(int dma, void (*func)());

/* DsDataCallback */
void DsDataCallback(void (*func)())
{
    DMACallback(3, func);
}
