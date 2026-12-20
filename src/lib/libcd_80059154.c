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
extern int D_800B9320;
extern int D_800B931C;
extern int D_800B9314;
extern int D_800B9304;
extern short D_800B92FC;
extern int D_800B92F8;
extern int D_800B9370;
extern int D_8007D1E0;
extern u_char *D_8007D548;
extern u_char *D_8007D554;
extern CdlLOC D_800BB778;
extern int D_800BB77C;
extern void (*D_800BB788)(void);

extern void func_80059464(int start, u_long n);   /* init_ring_status */
extern void func_80051564(void);                  /* EnterCriticalSection */
extern void func_80051574(void);                  /* ExitCriticalSection */
extern void *func_80067140(void *func);           /* DsDataCallback */
extern void *func_80067118(void *func);           /* DsReadyCallback */
extern void *func_8005654C(void *func);           /* CdDataCallback */
extern void *func_8005611C(void *func);           /* CdReadyCallback */
extern int func_8005A178(CdlLOC *p);              /* CdPosToInt */
extern CdlLOC *func_8005A074(int i, CdlLOC *p);   /* CdIntToPos */

/* StClearRing */
void func_80059154(void)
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
#ifdef NON_MATCHING
/* ASPSX keeps the load-delay nop before jal when it moves the sb into the slot; GNU as drops it */
void func_800591B4(void)
{
    func_80051564();
    if (D_8007D1E0 == 1) {
        func_80067140(0);
        func_80067118(0);
    } else {
        func_8005654C(0);
        func_8005611C(0);
    }
    *D_8007D548 = 0;
    *D_8007D554 = 0;
    func_80051574();
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libcd_80059154", func_800591B4);
#endif

/* data_ready_callback */
#ifdef NON_MATCHING
/* scheduler loads D_800B931C before h->unk8 */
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
#else
INCLUDE_ASM("asm/nonmatchings/lib/libcd_80059154", func_80059234);
#endif

/* StGetBackloc */
int func_800592C0(CdlLOC *loc)
{
    if (D_800B9370 != 0)
        return -1;
    func_8005A074(func_8005A178(&D_800BB778) + 1, loc);
    return D_800BB77C;
}
