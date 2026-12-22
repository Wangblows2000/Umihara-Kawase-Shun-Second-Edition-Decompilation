#include "lib.h"

/* libcd sys.c */

typedef void (*CdlCB)(u_char, u_char *);

extern u_char D_8007D1CC;   /* CD_status */
extern u_char D_8007D1DC;   /* CD_mode */
extern u_char D_8007D1DD;   /* CD_com */
extern u_char D_8007D1D8[]; /* CD_pos */
extern int D_8007D1C8;      /* CD_debug */
extern CdlCB D_8007D1C0;    /* CD_cbsync */
extern CdlCB D_8007D1C4;    /* CD_cbready */
extern int D_8007D138[];    /* CD_comstr parameter table */
extern char *D_8007D1E4[];  /* CD_comstr */
extern char *D_8007D264[];  /* CD_intstr */
extern char D_80010F5C[];   /* "none" */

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
    return D_8007D1CC;
}

/* CdMode */
int CdMode(void)
{
    return D_8007D1DC;
}

/* CdLastCom */
int CdLastCom(void)
{
    return D_8007D1DD;
}

/* CdLastPos */
u_char *CdLastPos(void)
{
    return D_8007D1D8;
}

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80055F84", D_80010F5C);

/* CdReset2 */
/* original copies CD_initintr()'s result to $v1 before the test: that is the
   GCC 2.8 jump.c transform `if (c) { x = a; goto l; } x = b;` ->
   `x = a; if (c) goto l; x = b;` (gcc-2.8.1 cc1 matches this draft as is).
   Backporting it to the lib cc1 also matches func_8005DB84 but breaks
   _sync and SpuGetKeyStatus, so it is not applied. */
int func_80055FC0(int mode)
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
    int old = D_8007D1C8;
    D_8007D1C8 = level;
    return old;
}

/* CdComstr */
char *CdComstr(u_char com)
{
    return com < 0x1c ? D_8007D1E4[com] : D_80010F5C;
}

/* CdIntstr */
char *CdIntstr(u_char intr)
{
    return intr < 7 ? D_8007D264[intr] : D_80010F5C;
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
    CdlCB old = D_8007D1C0;
    D_8007D1C0 = func;
    return old;
}

/* CdReadyCallback */
CdlCB CdReadyCallback(CdlCB func)
{
    CdlCB old = D_8007D1C4;
    D_8007D1C4 = func;
    return old;
}

/* Retry loop shared by CdControl/CdControlF/CdControlB: 0 = ok, -1 = failed.
   Inlined; the callers' "ret + 1" is what gives CdControl its $s7 + 1. */
static inline int cd_control(u_char com, u_char *param, u_char *result, int async)
{
    CdlCB old = D_8007D1C0;
    int cnt = 4;

    while (cnt--) {
        D_8007D1C0 = 0;
        if (com != 1 && (D_8007D1CC & 0x10))
            CD_cw(1, 0, 0, 0);
        if (param == 0 || D_8007D138[com] == 0 || CD_cw(2, param, result, 0) == 0) {
            D_8007D1C0 = old;
            if (CD_cw(com, param, result, async) == 0)
                return 0;
        }
    }
    D_8007D1C0 = old;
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
