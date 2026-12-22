/* libcd streaming: StSetStream */

#include "lib.h"
#include "libcd/libcd_int.h"

/* mode 1: 24-bit pictures; func1 is called for each complete frame, func2 when
   the end frame is reached, or without one (0) when the ring is full to its end */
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
