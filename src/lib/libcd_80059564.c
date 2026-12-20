#include "lib.h"

extern u_long D_800B9330;
extern u_long D_800B930C;
extern u_long D_800B932C;

/* StSetMask */
void func_80059564(u_long mask, u_long start, u_long end)
{
    D_800B9330 = mask;
    D_800B930C = start;
    D_800B932C = end;
}
