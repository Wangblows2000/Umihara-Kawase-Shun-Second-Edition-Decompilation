/* libcd sys.c: public functions for commands and state */

#include "lib.h"
#include "libcd/libcd_int.h"
#include "psyq/libetc.h"

extern int CD_need_loc[]; /* by command: needs CdlSetloc before */

int CdStatus(void)
{
    return (u_char)CD_status;
}

int CdMode(void)
{
    return CD_mode;
}

int CdLastCom(void)
{
    return CD_com;
}

CdlLOC *CdLastPos(void)
{
    return (CdlLOC *)CD_pos;
}

/* mode 0: drive, 1: also the CD volume, 2: only the interrupt handler;
   returns 1, or 0 if the drive does not answer */
int CdReset(int mode)
{
    if (mode == 2) {
        CD_initintr();
        return 1;
    }
    if (CD_init())
        return 0;
    if (mode == 1 && CD_initvol())
        return 0;
    return 1;
}

void CdFlush(void)
{
    CD_flush();
}

/* the setting functions return the old value */
int CdSetDebug(int level)
{
    int old = CD_debug;
    CD_debug = level;
    return old;
}

char *CdComstr(u_char com)
{
    return com < CdlReadS + 1 ? CD_comstr[com] : "none";
}

char *CdIntstr(u_char intr)
{
    return intr < 7 ? CD_intstr[intr] : "none";
}

int CdSync(int mode, u_char *result)
{
    return CD_sync(mode, result);
}

int CdReady(int mode, u_char *result)
{
    return CD_ready(mode, result);
}

CdlCB CdSyncCallback(CdlCB func)
{
    CdlCB old = CD_cbsync;
    CD_cbsync = func;
    return old;
}

CdlCB CdReadyCallback(CdlCB func)
{
    CdlCB old = CD_cbready;
    CD_cbready = func;
    return old;
}

/* Sends a command, up to 4 times. If the command needs a position, param is
   that position and CdlSetloc is sent before it. Returns 0 or -1. */
static inline int cd_control(u_char com, u_char *param, u_char *result, int async)
{
    CdlCB old = CD_cbsync;
    int cnt = 4;

    while (cnt--) {
        CD_cbsync = 0;
        if (com != CdlNop && ((u_char)CD_status & CdlStatShellOpen))
            CD_cw(CdlNop, 0, 0, 0);
        if (param == 0 || CD_need_loc[com] == 0 || CD_cw(CdlSetloc, param, result, 0) == 0) {
            CD_cbsync = old;
            if (CD_cw(com, param, result, async) == 0)
                return 0;
        }
    }
    CD_cbsync = old;
    return -1;
}

/* sends a command and waits until the drive has taken it; 1 = ok */
int CdControl(u_char com, u_char *param, u_char *result)
{
    return cd_control(com, param, result, 0) + 1;
}

/* sends a command without waiting; 1 = ok */
int CdControlF(u_char com, u_char *param)
{
    return cd_control(com, param, 0, 1) + 1;
}

/* sends a command and waits for its end; 1 = ok */
int CdControlB(u_char com, u_char *param, u_char *result)
{
    int ret = cd_control(com, param, result, 0);

    return ret == 0 ? CD_sync(0, result) == CdlComplete : 0;
}

int CdMix(CdlATV *vol)
{
    CD_vol((u_char *)vol);
    return 1;
}

/* moves size words of the sector to madr and waits; 1 = ok */
int CdGetSector(void *madr, int size)
{
    return CD_getsector(madr, size) == 0;
}

/* the same without waiting; CdDataSync tells the end */
int CdGetSector2(void *madr, int size)
{
    return CD_getsector2(madr, size) == 0;
}

void *CdDataCallback(void (*func)())
{
    return DMACallback(DMA_CDROM, func);
}

int CdDataSync(int mode)
{
    return CD_datasync(mode);
}
