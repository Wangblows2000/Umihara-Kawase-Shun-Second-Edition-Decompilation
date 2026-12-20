#include "lib.h"

extern void (*D_800BCB10[])();

/* DsSyncCallback */
void *func_80067104(void (*func)())
{
    void (*old)() = D_800BCB10[0];
    D_800BCB10[0] = func;
    return old;
}

extern void (*D_800BCB14[])();

/* DsReadyCallback */
void *func_80067118(void (*func)())
{
    void (*old)() = D_800BCB14[0];
    D_800BCB14[0] = func;
    return old;
}

extern void (*D_800BCB18[])();

/* DsStartReadySystemCallback */
void *func_8006712C(void (*func)())
{
    void (*old)() = D_800BCB18[0];
    D_800BCB18[0] = func;
    return old;
}

void *func_8005A534(int dma, void (*func)());

/* DsDataCallback */
void func_80067140(void (*func)())
{
    func_8005A534(3, func);
}
