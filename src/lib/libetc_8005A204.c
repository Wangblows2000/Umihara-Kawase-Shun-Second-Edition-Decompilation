#include "lib.h"

/* libetc pad.c: PadInit, PadRead, PadStop */

extern int D_800BB7B0;
extern u_long D_800BB7A0;

extern int func_8005A4D4(void);                    /* ResetCallback */
extern int func_800515B0(int mode, u_long *buf);   /* PAD_init */
extern int func_80051584(int val);                 /* ChangeClearPad */
extern void func_8005A2A4(void);                   /* PAD_dr */
extern void func_80051700(void);                   /* StopPAD */

/* PadInit */
void func_8005A204(int mode)
{
    D_800BB7B0 = mode;
    D_800BB7A0 = -1;
    func_8005A4D4();
    func_800515B0(0x20000001, &D_800BB7A0);
    func_80051584(0);
}

/* PadRead */
u_long func_8005A250(int id)
{
    func_8005A2A4();
    return ~D_800BB7A0;
}

/* PadStop */
void func_8005A278(void)
{
    func_80051700();
}
