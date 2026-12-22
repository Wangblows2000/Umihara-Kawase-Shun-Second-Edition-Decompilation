/* libcd event.c: CdInit and the callbacks it installs, which only send events */

#include "lib.h"
#include "libcd/libcd_int.h"
#include "psyq/libapi.h"
#include "psyq/stdio.h"

int cdinit_reset(void);
void def_cbsync(void);
void def_cbready(void);
void def_cbread(void);

/* resets the drive, up to 5 times, and installs the callbacks; 1 = ok */
int CdInit(void)
{
    int i = 4;

    while (cdinit_reset() != 1) {
        if (--i == -1) {
            printf("CdInit: Init failed\n");
            return 0;
        }
    }
    CD_cbsync = (CdlCB)def_cbsync;
    CD_cbready = (CdlCB)def_cbready;
    CD_cbread = (CdlCB)def_cbread;
    CD_read_mode = 0;
    return 1;
}

int cdinit_reset(void)
{
    if (CD_init())
        return 0;
    return CD_initvol() == 0;
}

void def_cbsync(void)
{
    DeliverEvent(HwCdRom, EvSpCOMP);
}

void def_cbready(void)
{
    DeliverEvent(HwCdRom, EvSpDR);
}

void def_cbread(void)
{
    DeliverEvent(HwCdRom, EvSpDR);
}
