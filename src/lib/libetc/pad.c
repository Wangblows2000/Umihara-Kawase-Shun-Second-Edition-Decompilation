#include "lib.h"
#include "psyq/libapi.h"
#include "psyq/libetc.h"

/* libetc pad.c: controllers with the BIOS */

extern int PadMode;
extern u_long PadIdentifier_buf; /* buttons of both ports, 0 = pressed */

extern void PAD_dr(void);

void PadInit(int mode)
{
    PadMode = mode;
    PadIdentifier_buf = -1;
    ResetCallback();
    PAD_init(0x20000001, &PadIdentifier_buf);
    ChangeClearPad(0);
}

u_long PadRead(int id)
{
    PAD_dr();
    return ~PadIdentifier_buf;
}

void PadStop(void)
{
    StopPAD();
}
