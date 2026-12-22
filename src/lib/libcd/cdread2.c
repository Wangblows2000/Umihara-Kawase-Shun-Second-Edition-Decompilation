/* libcd cdread2.c: CdRead2 and the callback it installs */

#include "lib.h"
#include "libcd/libcd_int.h"

void st_cd_ready(void);

/* starts reading without retries; with CdlModeStream into the ring buffer */
int CdRead2(long mode)
{
    u_char param[4];

    param[0] = mode;
    CdControl(CdlSetmode, param, 0);
    if (mode & CdlModeStream) {
        if (mode & CdlModeSize1)
            StMode = 0;
        else
            StMode = 1;
        CdDataCallback(data_ready_callback);
        CdReadyCallback((CdlCB)st_cd_ready);
    }
    return CdControl(CdlReadS, 0, 0);
}

void st_cd_ready(void)
{
    StCdInterrupt();
}
