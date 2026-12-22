#include "lib.h"

/* libetc pad.c: PadInit, PadRead, PadStop */

extern int PadMode;
extern u_long PadIdentifier_buf;

extern int ResetCallback(void);                    /* ResetCallback */
extern int PAD_init(int mode, u_long *buf);   /* PAD_init */
extern int ChangeClearPad(int val);                 /* ChangeClearPad */
extern void PAD_dr(void);                   /* PAD_dr */
extern void StopPAD(void);                   /* StopPAD */

/* PadInit */
void PadInit(int mode)
{
    PadMode = mode;
    PadIdentifier_buf = -1;
    ResetCallback();
    PAD_init(0x20000001, &PadIdentifier_buf);
    ChangeClearPad(0);
}

/* PadRead */
u_long PadRead(int id)
{
    PAD_dr();
    return ~PadIdentifier_buf;
}

/* PadStop */
void PadStop(void)
{
    StopPAD();
}
