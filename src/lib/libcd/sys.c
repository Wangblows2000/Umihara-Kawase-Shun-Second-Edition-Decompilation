#include "lib.h"
#include "libcd/libcd_int.h"
#include "psyq/libetc.h"

/* libcd sys.c: public functions for commands and state */

extern int CD_need_loc[];  /* by command: needs CdlSetloc before */
extern char str_cd_none[]; /* "none" */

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

INCLUDE_RODATA("asm/nonmatchings/lib/libcd/sys", str_cd_none);

/* original copies CD_initintr()'s result to $v1 before the test: that is the
   GCC 2.8 jump.c transform `if (c) { x = a; goto l; } x = b;` ->
   `x = a; if (c) goto l; x = b;` (gcc-2.8.1 cc1 matches this draft as is).
   Backporting it to the lib cc1 also matches _SsReadDeltaValue but breaks
   _sync and SpuGetKeyStatus, so it is not applied. */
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

int CdSetDebug(int level)
{
    int old = CD_debug;
    CD_debug = level;
    return old;
}

char *CdComstr(u_char com)
{
    return com < 0x1c ? CD_comstr[com] : str_cd_none;
}

char *CdIntstr(u_char intr)
{
    return intr < 7 ? CD_intstr[intr] : str_cd_none;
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

/* Retry loop shared by CdControl/CdControlF/CdControlB: 0 = ok, -1 = failed.
   Inlined; the callers' "ret + 1" is what gives CdControl its $s7 + 1. */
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

int CdControl(u_char com, u_char *param, u_char *result)
{
    return cd_control(com, param, result, 0) + 1;
}

int CdControlF(u_char com, u_char *param)
{
    return cd_control(com, param, 0, 1) + 1;
}

int CdControlB(u_char com, u_char *param, u_char *result)
{
    int ret = cd_control(com, param, result, 0);

    return ret == 0 ? CD_sync(0, result) == 2 : 0;
}

int CdMix(CdlATV *vol)
{
    CD_vol((u_char *)vol);
    return 1;
}

int CdGetSector(void *madr, int size)
{
    return CD_getsector(madr, size) == 0;
}

int CdGetSector2(void *madr, int size)
{
    return CD_getsector2(madr, size) == 0;
}

void *CdDataCallback(void (*func)())
{
    return DMACallback(3, func);
}

int CdDataSync(int mode)
{
    return CD_datasync(mode);
}
