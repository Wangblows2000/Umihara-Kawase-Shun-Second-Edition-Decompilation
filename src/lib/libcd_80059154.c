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

extern StHEAD *D_800B9338;  /* ring */
extern u_long D_800B933C;   /* ring size */
extern int D_800B9324;
extern volatile int D_800B9320;
extern int D_800B931C;
extern int D_800B9314;
extern int D_800B9304;
extern short D_800B92FC;
extern int D_800B92F8;
extern int D_800B9370;
extern int D_8007D1E0;
extern volatile u_char *D_8007D548;
extern volatile u_char *D_8007D554;
extern CdlLOC D_800BB778;
extern volatile int D_800BB77C;
extern void (*D_800BB788)(void);

extern void func_80059464(int start, u_long n);   /* init_ring_status */
extern void EnterCriticalSection(void);                  /* EnterCriticalSection */
extern void ExitCriticalSection(void);                  /* ExitCriticalSection */
extern void *func_80067140(void *func);           /* DsDataCallback */
extern void *func_80067118(void *func);           /* DsReadyCallback */
extern void *CdDataCallback(void *func);           /* CdDataCallback */
extern void *CdReadyCallback(void *func);           /* CdReadyCallback */
extern int CdPosToInt(CdlLOC *p);              /* CdPosToInt */
extern CdlLOC *CdIntToPos(int i, CdlLOC *p);   /* CdIntToPos */

/* StClearRing */
void StClearRing(void)
{
    D_800B9324 = 0;
    D_800B9320 = 0;
    D_800B931C = 0;
    D_800B9314 = 0;
    func_80059464(0, D_800B933C);
    D_800B9304 = 0;
    D_800B92FC = 0;
    D_800B92F8 = 0;
}

/* StUnSetRing */
/* volatile registers: reorg leaves the stores out of the jal slot, so the
   assembler fills it and keeps the load-delay nop */
void StUnSetRing(void)
{
    EnterCriticalSection();
    if (D_8007D1E0 == 1) {
        func_80067140(0);
        func_80067118(0);
    } else {
        CdDataCallback(0);
        CdReadyCallback(0);
    }
    *D_8007D548 = 0;
    *D_8007D554 = 0;
    ExitCriticalSection();
}

/* data_ready_callback */
/* volatile D_800B9320 / D_800BB77C keep the two stores in source order */
void func_80059234(void)
{
    StHEAD *h = &D_800B9338[D_800B9320];

    h->status = 2;
    D_800BB778 = h->loc;
    D_800BB77C = h->unk8;
    D_800B9320 = D_800B931C;
    if (D_800BB788)
        D_800BB788();
    D_800B9314 = 0;
}

/* StGetBackloc */
int func_800592C0(CdlLOC *loc)
{
    if (D_800B9370 != 0)
        return -1;
    CdIntToPos(CdPosToInt(&D_800BB778) + 1, loc);
    return D_800BB77C;
}
