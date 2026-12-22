/* libcd streaming: StSetMask */

#include "lib.h"
#include "libcd/libcd_int.h"

/* mask 1: wait for the frame start; end 0: no last frame */
void StSetMask(u_long mask, u_long start, u_long end)
{
    StSTART_FLAG = mask;
    StStartFrame = start;
    StEndFrame = end;
}
