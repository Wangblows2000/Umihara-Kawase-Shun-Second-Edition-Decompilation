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

extern int func_80056AF8(int mode, u_char *result);         /* CD_sync */
extern int func_80056D78(int mode, u_char *result);         /* CD_ready */
extern int func_80057040(u_char com, u_char *param, u_char *result, int async); /* CD_cw */
extern int func_8005744C(void *vol);                        /* CD_vol */
extern void func_800574D4(void);                            /* CD_flush */
extern int func_800575A8(void);                             /* CD_initintr */
extern int func_80057698(void);                             /* CD_initvol */
extern int func_800576E4(void);                             /* CD_init */
extern int func_800578C4(int mode);                         /* CD_datasync */
extern int func_80057A2C(void *madr, int size);             /* CD_getsector */
extern int func_80057B2C(void *madr, int size);             /* CD_getsector2 */
extern void *func_8005A534(int ch, void *func);             /* DMACallback */

/* CdStatus */
int func_80055F84(void)
{
    return D_8007D1CC;
}

/* CdMode */
int func_80055F94(void)
{
    return D_8007D1DC;
}

/* CdLastCom */
int func_80055FA4(void)
{
    return D_8007D1DD;
}

/* CdLastPos */
u_char *func_80055FB4(void)
{
    return D_8007D1D8;
}

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80055F84", D_80010F5C);

/* CdReset2 */
/* original copies CD_initintr()'s result to $v1 before the test: that is the
   GCC 2.8 jump.c transform `if (c) { x = a; goto l; } x = b;` ->
   `x = a; if (c) goto l; x = b;` (gcc-2.8.1 cc1 matches this draft as is).
   Backporting it to the lib cc1 also matches func_8005DB84 but breaks
   func_80055268 and func_8005C514, so it is not applied. */
#ifdef NON_MATCHING
int func_80055FC0(int mode)
{
    if (mode == 2) {
        func_80057698();
        return 1;
    }
    if (func_800576E4())
        return 0;
    if (mode == 1 && func_800575A8())
        return 0;
    return 1;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libcd_80055F84", func_80055FC0);
#endif

/* CdFlush */
void func_8005602C(void)
{
    func_800574D4();
}

/* CdSetDebug */
int func_8005604C(int level)
{
    int old = D_8007D1C8;
    D_8007D1C8 = level;
    return old;
}

/* CdComstr */
char *func_80056060(u_char com)
{
    return com < 0x1c ? D_8007D1E4[com] : D_80010F5C;
}

/* CdIntstr */
char *func_80056094(u_char intr)
{
    return intr < 7 ? D_8007D264[intr] : D_80010F5C;
}

/* CdSync */
int func_800560C8(int mode, u_char *result)
{
    return func_80056AF8(mode, result);
}

/* CdReady */
int func_800560E8(int mode, u_char *result)
{
    return func_80056D78(mode, result);
}

/* CdSyncCallback */
CdlCB func_80056108(CdlCB func)
{
    CdlCB old = D_8007D1C0;
    D_8007D1C0 = func;
    return old;
}

/* CdReadyCallback */
CdlCB func_8005611C(CdlCB func)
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
            func_80057040(1, 0, 0, 0);
        if (param == 0 || D_8007D138[com] == 0 || func_80057040(2, param, result, 0) == 0) {
            D_8007D1C0 = old;
            if (func_80057040(com, param, result, async) == 0)
                return 0;
        }
    }
    D_8007D1C0 = old;
    return -1;
}

/* CdControl */
int func_80056130(u_char com, u_char *param, u_char *result)
{
    return cd_control(com, param, result, 0) + 1;
}

/* CdControlF */
int func_8005626C(u_char com, u_char *param)
{
    return cd_control(com, param, 0, 1) + 1;
}

/* CdControlB */
int func_800563A0(u_char com, u_char *param, u_char *result)
{
    int ret = cd_control(com, param, result, 0);

    return ret == 0 ? func_80056AF8(0, result) == 2 : 0;
}

/* CdMix */
int func_800564EC(void *vol)
{
    func_8005744C(vol);
    return 1;
}

/* CdGetSector */
int func_8005650C(void *madr, int size)
{
    return func_80057A2C(madr, size) == 0;
}

/* CdGetSector2 */
int func_8005652C(void *madr, int size)
{
    return func_80057B2C(madr, size) == 0;
}

/* CdDataCallback */
void *func_8005654C(void *func)
{
    return func_8005A534(3, func);
}

/* CdDataSync */
int func_80056570(int mode)
{
    return func_800578C4(mode);
}
