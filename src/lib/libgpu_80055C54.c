#include "lib.h"

typedef struct { unsigned addr : 24; unsigned len : 8; u_char r0, g0, b0, code; } P_TAG;

/* SetSemiTrans */
void func_80055C54(void *p, int abe)
{
    if (abe)
        ((P_TAG *)p)->code |= 2;
    else
        ((P_TAG *)p)->code &= ~2;
}
