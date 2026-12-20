#include "lib.h"

typedef struct { unsigned addr : 24; unsigned len : 8; u_char r0, g0, b0, code; } P_TAG;

/* AddPrims */
void func_80055C14(void *ot, void *p0, void *p1)
{
    ((P_TAG *)p1)->addr = ((P_TAG *)ot)->addr;
    ((P_TAG *)ot)->addr = (u_long)p0;
}
