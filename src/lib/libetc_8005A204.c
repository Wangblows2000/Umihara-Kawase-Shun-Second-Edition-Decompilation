#include "lib.h"

/* libetc pad.c: PadInit, PadRead, PadStop */

extern int D_800BB7B0;
extern u_long D_800BB7A0;

extern int ResetCallback(void);                    /* ResetCallback */
extern int PAD_init(int mode, u_long *buf);   /* PAD_init */
extern int ChangeClearPad(int val);                 /* ChangeClearPad */
extern void PAD_dr(void);                   /* PAD_dr */
extern void StopPAD(void);                   /* StopPAD */

/* PadInit */
void PadInit(int mode)
{
    D_800BB7B0 = mode;
    D_800BB7A0 = -1;
    ResetCallback();
    PAD_init(0x20000001, &D_800BB7A0);
    ChangeClearPad(0);
}

/* PadRead */
u_long PadRead(int id)
{
    PAD_dr();
    return ~D_800BB7A0;
}

/* PadStop */
void PadStop(void)
{
    StopPAD();
}
