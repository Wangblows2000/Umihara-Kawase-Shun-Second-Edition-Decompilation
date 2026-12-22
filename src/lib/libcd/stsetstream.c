#include "lib.h"

extern int StEmu_Addr;
extern void (*StFunc1)(void);
extern int StRgb24;
extern int StCurChannel;
extern int StCHANNEL;
extern short Stsector_offset;
extern int Stframe_no;
extern void (*StFunc2)(void);

extern void StSetMask(u_long mask, u_long start, u_long end); /* StSetMask */

/* StSetStream */
void StSetStream(u_long mode, u_long start_frame, u_long end_frame, void (*func1)(void), void (*func2)(void))
{
    StSetMask(1, start_frame, end_frame);
    StEmu_Addr = 0;
    StFunc1 = func1;
    StRgb24 = mode & 1;
    StCurChannel = 0;
    StCHANNEL = 0;
    Stsector_offset = 0;
    Stframe_no = 0;
    StFunc2 = func2;
}
