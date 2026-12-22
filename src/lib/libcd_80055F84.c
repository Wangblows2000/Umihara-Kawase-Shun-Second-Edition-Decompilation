#include "lib.h"

/* libcd sys.c */

typedef void (*CdlCB)(u_char, u_char *);

extern u_char CD_status;   /* CD_status */
extern u_char CD_mode;   /* CD_mode */
extern u_char CD_com;   /* CD_com */
extern u_char CD_pos[]; /* CD_pos */
extern int CD_debug;      /* CD_debug */
extern CdlCB CD_cbsync;    /* CD_cbsync */
extern CdlCB CD_cbready;    /* CD_cbready */
extern int CD_need_loc[];    /* CD_comstr parameter table */
extern char *CD_comstr[];  /* CD_comstr */
extern char *CD_intstr[];  /* CD_intstr */
extern char str_cd_none[];   /* "none" */

extern int CD_sync(int mode, u_char *result);         /* CD_sync */
extern int CD_ready(int mode, u_char *result);         /* CD_ready */
extern int CD_cw(u_char com, u_char *param, u_char *result, int async); /* CD_cw */
extern int CD_vol(void *vol);                        /* CD_vol */
extern void CD_flush(void);                            /* CD_flush */
extern int CD_initvol(void);                             /* CD_initintr */
extern int CD_initintr(void);                             /* CD_initvol */
extern int CD_init(void);                             /* CD_init */
extern int CD_datasync(int mode);                         /* CD_datasync */
extern int CD_getsector(void *madr, int size);             /* CD_getsector */
extern int CD_getsector2(void *madr, int size);             /* CD_getsector2 */
extern void *DMACallback(int ch, void *func);             /* DMACallback */

/* CdStatus */
int CdStatus(void)
{
    return CD_status;
}

/* CdMode */
int CdMode(void)
{
    return CD_mode;
}

/* CdLastCom */
int CdLastCom(void)
{
    return CD_com;
}

/* CdLastPos */
u_char *CdLastPos(void)
{
    return CD_pos;
}

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80055F84", str_cd_none);

/* CdReset2 */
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

/* CdFlush */
void CdFlush(void)
{
    CD_flush();
}

/* CdSetDebug */
int CdSetDebug(int level)
{
    int old = CD_debug;
    CD_debug = level;
    return old;
}

/* CdComstr */
char *CdComstr(u_char com)
{
    return com < 0x1c ? CD_comstr[com] : str_cd_none;
}

/* CdIntstr */
char *CdIntstr(u_char intr)
{
    return intr < 7 ? CD_intstr[intr] : str_cd_none;
}

/* CdSync */
int CdSync(int mode, u_char *result)
{
    return CD_sync(mode, result);
}

/* CdReady */
int CdReady(int mode, u_char *result)
{
    return CD_ready(mode, result);
}

/* CdSyncCallback */
CdlCB CdSyncCallback(CdlCB func)
{
    CdlCB old = CD_cbsync;
    CD_cbsync = func;
    return old;
}

/* CdReadyCallback */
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
        if (com != 1 && (CD_status & 0x10))
            CD_cw(1, 0, 0, 0);
        if (param == 0 || CD_need_loc[com] == 0 || CD_cw(2, param, result, 0) == 0) {
            CD_cbsync = old;
            if (CD_cw(com, param, result, async) == 0)
                return 0;
        }
    }
    CD_cbsync = old;
    return -1;
}

/* CdControl */
int CdControl(u_char com, u_char *param, u_char *result)
{
    return cd_control(com, param, result, 0) + 1;
}

/* CdControlF */
int CdControlF(u_char com, u_char *param)
{
    return cd_control(com, param, 0, 1) + 1;
}

/* CdControlB */
int CdControlB(u_char com, u_char *param, u_char *result)
{
    int ret = cd_control(com, param, result, 0);

    return ret == 0 ? CD_sync(0, result) == 2 : 0;
}

/* CdMix */
int CdMix(void *vol)
{
    CD_vol(vol);
    return 1;
}

/* CdGetSector */
int CdGetSector(void *madr, int size)
{
    return CD_getsector(madr, size) == 0;
}

/* CdGetSector2 */
int CdGetSector2(void *madr, int size)
{
    return CD_getsector2(madr, size) == 0;
}

/* CdDataCallback */
void *CdDataCallback(void *func)
{
    return DMACallback(3, func);
}

/* CdDataSync */
int CdDataSync(int mode)
{
    return CD_datasync(mode);
}
