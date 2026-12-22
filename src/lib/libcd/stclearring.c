#include "lib.h"
#include "libcd/libcd_int.h"
#include "psyq/libapi.h"
#include "psyq/libds.h"

/* libcd streaming: StClearRing, StUnSetRing, data_ready_callback, StGetBackloc */

extern volatile int StRingIdx2;
extern int DS_active; /* 1: libds is in use */
extern volatile u_char *cdread2_CDREG0;
extern volatile u_char *cdread2_CDREG3;
extern CdlLOC StLastLoc; /* last complete frame */
extern volatile int StLastFrame;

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

/* volatile registers: reorg leaves the stores out of the jal slot, so the
   assembler fills it and keeps the load-delay nop */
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

/* volatile StRingIdx2 / StLastFrame keep the two stores in source order */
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

int StGetBackloc(CdlLOC *loc)
{
    if (StMode != 0)
        return -1;
    CdIntToPos(CdPosToInt(&StLastLoc) + 1, loc);
    return StLastFrame;
}
