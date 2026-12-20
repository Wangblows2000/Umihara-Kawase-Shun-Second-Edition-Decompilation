#include "lib.h"

typedef struct { unsigned addr : 24; unsigned len : 8; u_char r0, g0, b0, code; } P_TAG;

/* SetShadeTex */
void func_80055C84(void *p, int tge)
{
    if (tge)
        ((P_TAG *)p)->code |= 1;
    else
        ((P_TAG *)p)->code &= ~1;
}
