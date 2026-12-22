#include "lib.h"

extern u_long StSTART_FLAG;
extern u_long StStartFrame;
extern u_long StEndFrame;

/* StSetMask */
void StSetMask(u_long mask, u_long start, u_long end)
{
    StSTART_FLAG = mask;
    StStartFrame = start;
    StEndFrame = end;
}
