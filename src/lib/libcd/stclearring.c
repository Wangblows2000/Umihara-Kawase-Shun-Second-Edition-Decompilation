#include "lib.h"

/* libcd streaming: StClearRing, StUnSetRing, data_ready_callback, StGetBackloc */

typedef struct {
    u_char minute, second, sector, track;
} CdlLOC;

/* 32-byte sector header in the ring */
typedef struct {
    short status;
    short unk2;
    short unk4;
    short n;
    int unk8;
    int unkC[4];
    CdlLOC loc;
} StHEAD;

extern StHEAD *StRingAddr;  /* ring */
extern u_long StRingSize;   /* ring size */
extern int StRingIdx3;
extern volatile int StRingIdx2;
extern int StRingIdx1;
extern int StFinalSector;
extern int StCdIntrFlag;
extern short Stsector_offset;
extern int Stframe_no;
extern int StMode;
extern int DS_active;
extern volatile u_char *cdread2_CDREG0;
extern volatile u_char *cdread2_CDREG3;
extern CdlLOC StLastLoc;
extern volatile int StLastFrame;
extern void (*StFunc1)(void);

extern void init_ring_status(int start, u_long n);   /* init_ring_status */
extern void EnterCriticalSection(void);                  /* EnterCriticalSection */
extern void ExitCriticalSection(void);                  /* ExitCriticalSection */
extern void *DsDataCallback(void *func);           /* DsDataCallback */
extern void *DsReadyCallback(void *func);           /* DsReadyCallback */
extern void *CdDataCallback(void *func);           /* CdDataCallback */
extern void *CdReadyCallback(void *func);           /* CdReadyCallback */
extern int CdPosToInt(CdlLOC *p);              /* CdPosToInt */
extern CdlLOC *CdIntToPos(int i, CdlLOC *p);   /* CdIntToPos */

/* StClearRing */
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

/* StUnSetRing */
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

/* data_ready_callback */
/* volatile StRingIdx2 / StLastFrame keep the two stores in source order */
void data_ready_callback(void)
{
    StHEAD *h = &StRingAddr[StRingIdx2];

    h->status = 2;
    StLastLoc = h->loc;
    StLastFrame = h->unk8;
    StRingIdx2 = StRingIdx1;
    if (StFunc1)
        StFunc1();
    StFinalSector = 0;
}

/* StGetBackloc */
int StGetBackloc(CdlLOC *loc)
{
    if (StMode != 0)
        return -1;
    CdIntToPos(CdPosToInt(&StLastLoc) + 1, loc);
    return StLastFrame;
}
