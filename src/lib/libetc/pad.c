/* libetc pad.c: controllers with the BIOS */

#include "lib.h"
#include "psyq/libapi.h"
#include "psyq/libetc.h"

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

/* buttons of both ports, 1 = pressed; port 1 is the low half; id is not used */
u_long PadRead(int id)
{
    PAD_dr();
    return ~PadIdentifier_buf;
}

void PadStop(void)
{
    StopPAD();
}
