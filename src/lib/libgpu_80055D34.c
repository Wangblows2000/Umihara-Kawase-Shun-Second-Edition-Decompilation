#include "lib.h"

typedef struct { unsigned addr : 24; unsigned len : 8; u_char r0, g0, b0, code; } P_TAG;

/* SetTile */
void func_80055D34(void *p)
{
    ((P_TAG *)p)->len = 3;
    ((P_TAG *)p)->code = 0x60;
}
