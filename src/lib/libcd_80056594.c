#include "lib.h"

/* libcd bios.c */

typedef void (*CdlCB)(u_char, u_char *);

typedef struct {
    u_char sync;  /* 0x0 */
    u_char ready; /* 0x1 */
    u_char c;     /* 0x2 */
} CD_INTR;

extern volatile u_char *D_8007D484; /* CD reg0 (index/status) */
extern volatile u_char *D_8007D488; /* CD reg1 */
extern volatile u_char *D_8007D48C; /* CD reg2 */
extern volatile u_char *D_8007D490; /* CD reg3 */
extern volatile int *D_8007D494;    /* COM_DELAY */
extern volatile u_short *D_8007D498; /* SPU */
extern volatile int *D_8007D4B8;    /* CD delay */
extern volatile int *D_8007D4BC;    /* DPCR */
extern volatile int *D_8007D4C0;    /* DMA3 MADR */
extern volatile int *D_8007D4C4;    /* DMA3 BCR */
extern volatile int *D_8007D4C8;    /* DMA3 CHCR */
extern volatile CD_INTR D_8007D49C; /* sync / ready interrupt status */
extern int D_8007D4A0;

extern int D_8007D1CC;   /* CD_status */
extern int D_8007D1D0;   /* CD_status1 */
extern u_char D_8007D1DC; /* CD_mode */
extern u_char D_8007D1DD; /* CD_com */
extern u_char D_8007D1D8[]; /* CD_pos */
extern int D_8007D1C8;   /* CD_debug */
extern CdlCB D_8007D1C0; /* CD_cbsync */
extern CdlCB D_8007D1C4; /* CD_cbready */
extern char *D_8007D1E4[]; /* CD_comstr */
extern char *D_8007D264[]; /* CD_intstr */
extern int D_8007D304[];  /* commands that clear the ready status */
extern int D_8007D404[];  /* parameter count per command */

extern u_char D_800B9340[8]; /* sync result */
extern u_char D_800B9348[8]; /* ready result */
extern u_char D_800B9350[8];
typedef struct {
    int time;   /* 0x0 */
    int count;  /* 0x4 */
    char *name; /* 0x8 */
} CD_ALARM;
extern CD_ALARM D_800B9358; /* CD timeout alarm */

extern int D_8007D468;

extern char D_800110A8[]; /* "CD timeout: " */
extern char D_800110B8[]; /* "%s:(%s) Sync=%s, Ready=%s\n" */
extern char D_80011130[]; /* "CD_sync" */
extern char D_80011138[]; /* "CD_ready" */
extern char D_80011144[]; /* "%s...\n" */
extern char D_8001114C[]; /* "%s: no param\n" */
extern char D_8001115C[]; /* "CD_cw" */
extern char D_8001119C[]; /* "CD_init:" */
extern char D_800111A8[]; /* "addr=%08x\n" */
extern char D_800111B4[]; /* "CD_datasync" */

extern int func_80050974(char *fmt, ...);  /* printf */
extern int func_80057D04(char *s);         /* puts */
extern int func_8005A2B4(int mode);        /* VSync */
extern int func_8005A4D4(void);            /* ResetCallback */
extern void *func_8005A504(int irq, void (*func)()); /* InterruptCallback */
extern int func_8005A628(void);            /* CheckCallback */

int func_80056594(void);
void func_800574D4(void);

#define COPY8(d, s) { u_char *_d = (u_char *)(d), *_s = (u_char *)(s); int _n = 8; if (_d) while (_n--) *_d++ = *_s++; }


static inline void set_alarm(char *name)
{
    D_800B9358.time = func_8005A2B4(-1) + 960;
    D_800B9358.count = 0;
    D_800B9358.name = name;
}

static inline int get_alarm(void)
{
    if (D_800B9358.time < func_8005A2B4(-1) || D_800B9358.count++ > 0x3C0000) {
        func_80057D04(D_800110A8);
        func_80050974(D_800110B8, D_800B9358.name, D_8007D1E4[D_8007D1DD],
                      D_8007D264[D_8007D49C.sync], D_8007D264[D_8007D49C.ready]);
        func_800574D4();
        return -1;
    }
    return 0;
}

/* callback */
static inline void func_80057C24(void)
{
    u_char old = *D_8007D484 & 3;
    int intr;

    while ((intr = func_80056594())) {
        if ((intr & 4) && D_8007D1C4)
            D_8007D1C4(D_8007D49C.ready, D_800B9348);
        if ((intr & 2) && D_8007D1C0)
            D_8007D1C0(D_8007D49C.sync, D_800B9340);
    }
    *D_8007D484 = old;
}

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", D_80010F6C);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", D_800110A8);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", D_800110B8);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", D_800110D4);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", D_800110E0);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", D_800110FC);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", D_80011110);

/* getintr */
#ifdef NON_MATCHING
extern int D_8007D1D4;     /* shell open count */
extern int D_8007D284[];   /* commands whose Acknowledge completes them */
extern int D_8007D384[];   /* commands whose Acknowledge carries status */
extern char D_800110D4[];  /* "DiskError: " */
extern char D_800110E0[];  /* "com=%s,code=(%02x:%02x)\n" */
extern char D_800110FC[];  /* "CDROM: unknown intr" */
extern char D_80011110[];  /* "(%d)\n" */

int func_80056594(void)
{
    volatile u_char intr;
    u_char result[8];
    int i, j;
    int err = 0;

    *D_8007D484 = 1;
    intr = *D_8007D490 & 7;
    if (intr == 0)
        return 0;
    while (intr != (*D_8007D490 & 7))
        intr = *D_8007D490 & 7;
    for (i = 0; i < 8; i++) {
        if (!(*D_8007D484 & 0x20))
            break;
        result[i] = *D_8007D488;
    }
    for (j = i; j < 8; j++)
        result[j] = 0;
    *D_8007D484 = 1;
    *D_8007D490 = 7;
    *D_8007D48C = 7;
    if (intr != 3 || D_8007D384[D_8007D1DD]) {
        if (!(D_8007D1CC & 0x10) && (result[0] & 0x10))
            D_8007D1D4++;
        D_8007D1CC = result[0];
        D_8007D1D0 = result[1];
        err = result[0] & 0x1D;
    }
    if (intr == 5) {
        if (D_8007D1C8 > 2)
            func_80050974(D_800110D4);
        if (D_8007D1C8 > 2)
            func_80050974(D_800110E0, D_8007D1E4[D_8007D1DD], D_8007D1CC, D_8007D1D0);
    }
    switch (intr) {
    case 3:
        if (err) {
            D_8007D49C.sync = 5;
            COPY8(D_800B9340, result);
            return 2;
        }
        if (D_8007D284[D_8007D1DD]) {
            D_8007D49C.sync = 3;
            COPY8(D_800B9340, result);
            return 1;
        }
        D_8007D49C.sync = 2;
        COPY8(D_800B9340, result);
        return 2;
    case 2:
        D_8007D49C.sync = err ? 5 : 2;
        COPY8(D_800B9340, result);
        return 2;
    case 1:
        if (err && i == 1)
            err = 0;
        D_8007D49C.ready = err ? 5 : 1;
        COPY8(D_800B9348, result);
        *D_8007D484 = 0;
        *D_8007D490 = 0;
        return 4;
    case 4:
        D_8007D49C.ready = D_8007D49C.c = 4;
        COPY8(D_800B9350, result);
        COPY8(D_800B9348, result);
        return 4;
    case 5:
        D_8007D49C.sync = D_8007D49C.ready = 5;
        COPY8(D_800B9340, result);
        COPY8(D_800B9348, result);
        return 6;
    default:
        func_80057D04(D_800110FC);
        func_80050974(D_80011110, intr);
        return 0;
    }
}
#else
INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", jtbl_8001111C);

INCLUDE_ASM("asm/nonmatchings/lib/libcd_80056594", func_80056594);
#endif

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", D_80011130);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", D_80011138);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", D_80011144);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", D_8001114C);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", D_8001115C);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", D_8001119C);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", D_800111A8);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", D_800111B4);

/* CD_sync */
#ifdef NON_MATCHING
int func_80056AF8(int mode, u_char *result)
{
    u_char st;

    set_alarm(D_80011130);
    while (1) {
        if (get_alarm())
            return -1;
        if (func_8005A628())
            func_80057C24();
        if ((st = D_8007D49C.sync) == 2 || st == 5) {
            D_8007D49C.sync = 2;
            COPY8(result, D_800B9340);
            return st;
        }
        if (mode)
            return 0;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libcd_80056594", func_80056AF8);
#endif

/* CD_ready */
#ifdef NON_MATCHING
int func_80056D78(int mode, u_char *result)
{
    u_char st;

    set_alarm(D_80011138);
    while (1) {
        if (get_alarm())
            return -1;
        if (func_8005A628())
            func_80057C24();
        if ((st = D_8007D49C.c)) {
            D_8007D49C.c = 0;
            COPY8(result, D_800B9350);
            return st;
        }
        if ((st = D_8007D49C.ready)) {
            D_8007D49C.ready = 0;
            COPY8(result, D_800B9348);
            return st;
        }
        if (mode)
            return 0;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libcd_80056594", func_80056D78);
#endif

/* CD_cw */
#ifdef NON_MATCHING
int func_80057040(u_char com, u_char *param, u_char *result, int async)
{
    int i;

    if (D_8007D1C8 > 1)
        func_80050974(D_80011144, D_8007D1E4[com]);
    if (D_8007D404[com] && param == 0) {
        if (D_8007D1C8 > 0)
            func_80050974(D_8001114C, D_8007D1E4[com]);
        return -2;
    }
    func_80056AF8(0, 0);
    if (com == 2)
        for (i = 0; i < 4; i++)
            D_8007D1D8[i] = param[i];
    if (com == 14)
        D_8007D1DC = param[0];
    D_8007D49C.sync = 0;
    if (D_8007D304[com])
        D_8007D49C.ready = 0;
    *D_8007D484 = 0;
    for (i = 0; i < D_8007D404[com]; i++)
        *D_8007D48C = param[i];
    D_8007D1DD = com;
    *D_8007D488 = com;
    if (async)
        return 0;
    set_alarm(D_8001115C);
    while (D_8007D49C.sync == 0) {
        if (get_alarm())
            return -1;
        if (func_8005A628())
            func_80057C24();
    }
    COPY8(result, D_800B9340);
    return D_8007D49C.sync == 5 ? -1 : 0;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libcd_80056594", func_80057040);
#endif

/* CD_vol */
inline int func_8005744C(u_char *vol)
{
    *D_8007D484 = 2;
    *D_8007D48C = vol[0];
    *D_8007D490 = vol[1];
    *D_8007D484 = 3;
    *D_8007D488 = vol[2];
    *D_8007D48C = vol[3];
    *D_8007D490 = 0x20;
    return 0;
}

/* CD_flush */
inline void func_800574D4(void)
{
    *D_8007D484 = 1;
    while (*D_8007D490 & 7) {
        *D_8007D484 = 1;
        *D_8007D490 = 7;
        *D_8007D48C = 7;
    }
    D_8007D49C.ready = D_8007D49C.c = 0;
    D_8007D49C.sync = 2;
    *D_8007D484 = 0;
    *D_8007D490 = 0;
    *D_8007D494 = 0x1325;
}

/* CD_initvol */
int func_800575A8(void)
{
    u_char vol[4];

    if (D_8007D498[0x1B8 / 2] == 0 && D_8007D498[0x1BA / 2] == 0) {
        D_8007D498[0x180 / 2] = 0x3FFF;
        D_8007D498[0x182 / 2] = 0x3FFF;
    }
    D_8007D498[0x1B0 / 2] = 0x3FFF;
    D_8007D498[0x1B2 / 2] = 0x3FFF;
    D_8007D498[0x1AA / 2] = 0xC001;
    vol[0] = vol[2] = 0x80;
    vol[1] = vol[3] = 0;
    func_8005744C(vol);
    return 0;
}

/* CD_initintr */
inline void func_80057698(void)
{
    D_8007D1C4 = 0;
    D_8007D1C0 = 0;
    D_8007D1D0 = 0;
    D_8007D1CC = 0;
    func_8005A4D4();
    func_8005A504(2, func_80057C24);
}

/* CD_init */
#ifdef NON_MATCHING
int func_800576E4(void)
{
    func_80057D04(D_8001119C);
    func_80050974(D_800111A8, &D_8007D4A0);
    D_8007D1DD = 0;
    D_8007D1DC = 0;
    func_80057698();
    func_800574D4();
    func_80057040(1, 0, 0, 0);
    if (D_8007D1CC & 0x10)
        func_80057040(1, 0, 0, 0);
    if (func_80057040(10, 0, 0, 0))
        return -1;
    if (func_80057040(12, 0, 0, 0))
        return -1;
    if (func_80056AF8(0, 0) != 2)
        return -1;
    return 0;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libcd_80056594", func_800576E4);
#endif

/* CD_datasync */
int func_800578C4(int mode)
{
    set_alarm(D_800111B4);
    for (;;) {
        if (get_alarm())
            return -1;
        if (*D_8007D4C8 & 0x1000000) {
            if (mode)
                return 1;
        } else
            return 0;
    }
}

/* CD_getsector */
int func_80057A2C(void *madr, int size)
{
    *D_8007D484 = 0;
    *D_8007D490 = 0x80;
    *D_8007D4B8 = 0x20943;
    *D_8007D494 = 0x1323;
    *D_8007D4BC |= 0x8000;
    *D_8007D4C0 = (int)madr;
    *D_8007D4C4 = size | 0x10000;
    do
        ;
    while (!(*D_8007D484 & 0x40));
    *D_8007D4C8 = 0x11000000;
    while (*D_8007D4C8 & 0x1000000)
        ;
    *D_8007D494 = 0x1325;
    return 0;
}

/* CD_getsector2 */
int func_80057B2C(void *madr, int size)
{
    volatile int dummy;

    *D_8007D484 = 0;
    *D_8007D490 = 0x80;
    *D_8007D4B8 = 0x21020843;
    *D_8007D494 = 0x1325;
    *D_8007D4BC |= 0x8000;
    *D_8007D4C0 = (int)madr;
    *D_8007D4C4 = size | 0x10000;
    while (!(*D_8007D484 & 0x40))
        ;
    *D_8007D4C8 = 0x11400100;
    dummy = *D_8007D4C8;
    return 0;
}

/* CD_set_test_parmnum */
void func_80057C18(int n)
{
    D_8007D468 = n;
}
