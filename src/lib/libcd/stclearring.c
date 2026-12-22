/* libcd streaming: StClearRing, StUnSetRing, data_ready_callback, StGetBackloc */

#include "lib.h"
#include "libcd/libcd_int.h"
#include "psyq/libapi.h"
#include "psyq/libds.h"

extern volatile int StRingIdx2;
extern int DS_active; /* 1: libds is in use */
extern volatile u_char *cdread2_CDREG0;
extern volatile u_char *cdread2_CDREG3;
extern CdlLOC StLastLoc;         /* last complete frame: position of its first sector ... */
extern volatile int StLastFrame; /* ... and its number */

/* empties the ring buffer */
void StClearRing(void)
{
    StRingIdx3 = 0;
    StRingIdx2 = 0;
    StRingIdx1 = 0;
    StFinalSector = 0;
    init_ring_status(0, StRingSize);
    StCdIntrFlag = 0;
    Stsector_offset = 0;
    Stframe_no = 0;
}

/* ends streaming: removes the callbacks */
void StUnSetRing(void)
{
    EnterCriticalSection();
    if (DS_active == 1) {
        DsDataCallback(0);
        DsReadyCallback(0);
    } else {
        CdDataCallback(0);
        CdReadyCallback(0);
    }
    *cdread2_CDREG0 = 0;
    *cdread2_CDREG3 = 0;
    ExitCriticalSection();
}

/* DMA callback: the last sector of the frame has come, the frame is complete */
void data_ready_callback(void)
{
    StHEADER *h = &StRingAddr[StRingIdx2];

    h->id = StCOMPLETE;
    StLastLoc = h->loc;
    StLastFrame = h->frameCount;
    StRingIdx2 = StRingIdx1;
    if (StFunc1)
        StFunc1();
    StFinalSector = 0;
}

/* loc = position of the second sector of the last complete frame. Returns the frame
   number, or -1 if the sectors come without their position (StMode 1). */
int StGetBackloc(CdlLOC *loc)
{
    if (StMode != 0)
        return -1;
    CdIntToPos(CdPosToInt(&StLastLoc) + 1, loc);
    return StLastFrame;
}
