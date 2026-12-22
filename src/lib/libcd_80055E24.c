#include "lib.h"

/* libcd: CdInit, CdReset, _cbsync, _cbready, _cbread */

typedef void (*CdlCB)(u_char, u_char *);

extern CdlCB D_8007D1C0;    /* CD_cbsync */
extern CdlCB D_8007D1C4;    /* CD_cbready */
extern void *D_8007D128;    /* CD_cbread */
extern int D_8007D12C;
extern char D_80010F3C[];   /* "CdInit: Init failed\n" */

extern int printf(char *fmt, ...);     /* printf */
extern int CD_initvol(void);               /* CD_initintr */
extern int CD_init(void);               /* CD_init */
extern void DeliverEvent(u_long ev, u_long spec); /* DeliverEvent */

int CdReset(void);
void _cbsync(void);
void _cbready(void);
void _cbread(void);

/* CdInit */
int CdInit(void)
{
    int i = 4;

    while (CdReset() != 1) {
        if (--i == -1) {
            printf(D_80010F3C);
            return 0;
        }
    }
    D_8007D1C0 = (CdlCB)_cbsync;
    D_8007D1C4 = (CdlCB)_cbready;
    D_8007D128 = _cbread;
    D_8007D12C = 0;
    return 1;
}

/* CdReset */
int CdReset(void)
{
    if (CD_init())
        return 0;
    return CD_initvol() == 0;
}

/* _cbsync */
void _cbsync(void)
{
    DeliverEvent(0xF0000003, 0x20);
}

/* _cbready */
void _cbready(void)
{
    DeliverEvent(0xF0000003, 0x40);
}

/* _cbread */
void _cbread(void)
{
    DeliverEvent(0xF0000003, 0x40);
}

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80055E24", D_80010F3C);
