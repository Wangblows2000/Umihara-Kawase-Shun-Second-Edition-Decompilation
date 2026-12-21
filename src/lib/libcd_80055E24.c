#include "lib.h"

/* libcd: CdInit, CdReset, _cbsync, _cbready, _cbread */

typedef void (*CdlCB)(u_char, u_char *);

extern CdlCB D_8007D1C0;    /* CD_cbsync */
extern CdlCB D_8007D1C4;    /* CD_cbready */
extern void *D_8007D128;    /* CD_cbread */
extern int D_8007D12C;
extern char D_80010F3C[];   /* "CdInit: Init failed\n" */

extern int func_80050974(char *fmt, ...);     /* printf */
extern int func_800575A8(void);               /* CD_initintr */
extern int func_800576E4(void);               /* CD_init */
extern void func_80055F74(u_long ev, u_long spec); /* DeliverEvent */

int func_80055EB4(void);
void func_80055EF0(void);
void func_80055F18(void);
void func_80055F40(void);

/* CdInit */
int func_80055E24(void)
{
    int i = 4;

    while (func_80055EB4() != 1) {
        if (--i == -1) {
            func_80050974(D_80010F3C);
            return 0;
        }
    }
    D_8007D1C0 = (CdlCB)func_80055EF0;
    D_8007D1C4 = (CdlCB)func_80055F18;
    D_8007D128 = func_80055F40;
    D_8007D12C = 0;
    return 1;
}

/* CdReset */
int func_80055EB4(void)
{
    if (func_800576E4())
        return 0;
    return func_800575A8() == 0;
}

/* _cbsync */
void func_80055EF0(void)
{
    func_80055F74(0xF0000003, 0x20);
}

/* _cbready */
void func_80055F18(void)
{
    func_80055F74(0xF0000003, 0x40);
}

/* _cbread */
void func_80055F40(void)
{
    func_80055F74(0xF0000003, 0x40);
}

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80055E24", D_80010F3C);
