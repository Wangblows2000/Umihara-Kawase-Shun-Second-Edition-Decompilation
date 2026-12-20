#include "lib.h"

extern int D_800B9328;
extern void (*D_800BB788)(void);
extern int D_800B9300;
extern int D_800B9310;
extern int D_800B9308;
extern short D_800B92FC;
extern int D_800B92F8;
extern void (*D_800BB78C)(void);

extern void func_80059564(u_long mask, u_long start, u_long end); /* StSetMask */

/* StSetStream */
void func_80059324(u_long mode, u_long start_frame, u_long end_frame, void (*func1)(void), void (*func2)(void))
{
    func_80059564(1, start_frame, end_frame);
    D_800B9328 = 0;
    D_800BB788 = func1;
    D_800B9300 = mode & 1;
    D_800B9310 = 0;
    D_800B9308 = 0;
    D_800B92FC = 0;
    D_800B92F8 = 0;
    D_800BB78C = func2;
}
