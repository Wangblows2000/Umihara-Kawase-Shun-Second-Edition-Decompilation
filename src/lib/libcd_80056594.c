#include "lib.h"

/* libcd bios.c */

typedef void (*CdlCB)(u_char, u_char *);

typedef struct {
    u_char sync;  /* 0x0 */
    u_char ready; /* 0x1 */
    u_char c;     /* 0x2 */
} CD_INTR;

extern volatile u_char *CDREG0; /* CD reg0 (index/status) */
extern volatile u_char *CDREG1; /* CD reg1 */
extern volatile u_char *CDREG2; /* CD reg2 */
extern volatile u_char *CDREG3; /* CD reg3 */
extern volatile int *cd_COM_DELAY;    /* COM_DELAY */
extern volatile u_short *cd_SPU_reg; /* SPU */
extern volatile int *cd_CDROM_DELAY;    /* CD delay */
extern volatile int *cd_DPCR;    /* DPCR */
extern volatile int *D3_MADR;    /* DMA3 MADR */
extern volatile int *D3_BCR;    /* DMA3 BCR */
extern volatile int *D3_CHCR;    /* DMA3 CHCR */
extern volatile CD_INTR CD_intr; /* sync / ready interrupt status */
extern int CD_info;

extern int CD_status;   /* CD_status */
extern int CD_status1;   /* CD_status1 */
extern u_char CD_mode; /* CD_mode */
extern u_char CD_com; /* CD_com */
extern u_char CD_pos[]; /* CD_pos */
extern int CD_debug;   /* CD_debug */
extern CdlCB CD_cbsync; /* CD_cbsync */
extern CdlCB CD_cbready; /* CD_cbready */
extern char *CD_comstr[]; /* CD_comstr */
extern char *CD_intstr[]; /* CD_intstr */
/* per-command tables: [0] command is still pending after
   Acknowledge (a Complete interrupt follows), [1] command clears the ready status, [2] Acknowledge carries status, [3] parameter
   count */
extern int CD_com_table[4][32];

extern u_char CD_result_sync[8]; /* sync result */
extern u_char CD_result_ready[8]; /* ready result */
extern u_char CD_result_end[8];
typedef struct {
    int time;   /* 0x0 */
    int count;  /* 0x4 */
    char *name; /* 0x8 */
} CD_ALARM;
extern CD_ALARM CD_alarm; /* CD timeout alarm */

extern int CD_test_parmnum;

extern char str_CD_timeout[]; /* "CD timeout: " */
extern char str_cd_state[]; /* "%s:(%s) Sync=%s, Ready=%s\n" */
extern char str_CD_sync[]; /* "CD_sync" */
extern char str_CD_ready[]; /* "CD_ready" */
extern char str_cd_command[]; /* "%s...\n" */
extern char str_cd_no_param[]; /* "%s: no param\n" */
extern char str_CD_cw[]; /* "CD_cw" */
extern char str_CD_init[]; /* "CD_init:" */
extern char str_CD_init_addr[]; /* "addr=%08x\n" */
extern char str_CD_datasync[]; /* "CD_datasync" */

extern int printf(char *fmt, ...);  /* printf */
extern void puts(char *s);         /* puts */
extern int VSync(int mode);        /* VSync */
extern int ResetCallback(void);            /* ResetCallback */
extern void *InterruptCallback(int irq, void (*func)()); /* InterruptCallback */
extern int CheckCallback(void);            /* CheckCallback */

int getintr(void);
void CD_flush(void);

#define COPY8(d, s) { u_char *_d = (u_char *)(d), *_s = (u_char *)(s); int _n; if (_d) for (_n = 7; _n != -1; _n--) *_d++ = *_s++; }



static inline void set_alarm(char *name)
{
    CD_alarm.time = VSync(-1) + 960;
    CD_alarm.count = 0;
    CD_alarm.name = name;
}

static inline int get_alarm(void)
{
    if (CD_alarm.time < VSync(-1) || CD_alarm.count++ > 0x3C0000) {
        puts(str_CD_timeout);
        printf(str_cd_state, CD_alarm.name, CD_comstr[CD_com],
                      CD_intstr[CD_intr.sync], CD_intstr[CD_intr.ready]);
        CD_flush();
        return -1;
    }
    return 0;
}

/* callback */
static inline void callback(void)
{
    u_char old = *CDREG0 & 3;
    int intr;

    while ((intr = getintr())) {
        if ((intr & 4) && CD_cbready)
            CD_cbready(CD_intr.ready, CD_result_ready);
        if ((intr & 2) && CD_cbsync)
            CD_cbsync(CD_intr.sync, CD_result_sync);
    }
    *CDREG0 = old;
}

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", D_80010F6C);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", str_CD_timeout);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", str_cd_state);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", str_DiskError);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", str_cd_error_code);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", str_unknown_intr);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", str_intr_number);

/* getintr */
extern int CD_nopen;     /* shell open count */
extern char str_DiskError[];  /* "DiskError: " */
extern char str_cd_error_code[];  /* "com=%s,code=(%02x:%02x)\n" */
extern char str_unknown_intr[];  /* "CDROM: unknown intr" */
extern char str_intr_number[];  /* "(%d)\n" */

int getintr(void)
{
    volatile u_char intr, result[8];
    int i, j;
    int err = 0;

    *CDREG0 = 1;
    intr = *CDREG3 & 7;
    if (intr == 0)
        return 0;
    while (intr != (*CDREG3 & 7))
        intr = *CDREG3 & 7;
    for (i = 0; i < 8; i++) {
        if (!(*CDREG0 & 0x20))
            break;
        result[i] = *CDREG1;
    }
    for (j = i; j < 8; j++)
        result[j] = 0;
    *CDREG0 = 1;
    *CDREG3 = 7;
    *CDREG2 = 7;
    if (intr != 3 || CD_com_table[2][CD_com]) {
        if (!(CD_status & 0x10) && (result[0] & 0x10))
            CD_nopen++;
        CD_status = result[0];
        CD_status1 = result[1];
        err = CD_status & 0x1D;
    }
    if (intr == 5) {
        if (CD_debug > 2)
            printf(str_DiskError);
        if (CD_debug > 2)
            printf(str_cd_error_code, CD_comstr[CD_com], CD_status, CD_status1);
    }
    switch (intr) {
    case 3:
        if (err) {
            CD_intr.sync = 5;
            COPY8(CD_result_sync, result);
            return 2;
        }
        if (CD_com_table[0][CD_com]) {
            CD_intr.sync = 3;
            COPY8(CD_result_sync, result);
            return 1;
        }
        CD_intr.sync = 2;
        COPY8(CD_result_sync, result);
        return 2;
    case 2:
        CD_intr.sync = err ? 5 : 2;
        COPY8(CD_result_sync, result);
        return 2;
    case 1:
        if (err && i == 1)
            err = 0;
        CD_intr.ready = err ? 5 : 1;
        COPY8(CD_result_ready, result);
        *CDREG0 = 0;
        *CDREG3 = 0;
        return 4;
    case 4:
        CD_intr.ready = CD_intr.c = 4;
        COPY8(CD_result_end, result);
        COPY8(CD_result_ready, result);
        return 4;
    case 5:
        CD_intr.sync = CD_intr.ready = 5;
        COPY8(CD_result_sync, result);
        COPY8(CD_result_ready, result);
        return 6;
    default:
        puts(str_unknown_intr);
        printf(str_intr_number, intr);
        return 0;
    }
}

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", str_CD_sync);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", str_CD_ready);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", str_cd_command);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", str_cd_no_param);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", str_CD_cw);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", str_CD_init);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", str_CD_init_addr);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80056594", str_CD_datasync);

/* CD_sync */
int CD_sync(int mode, u_char *result)
{
    int st;

    set_alarm(str_CD_sync);
    while (1) {
        if (get_alarm())
            return -1;
        if (CheckCallback())
            callback();
        if ((st = CD_intr.sync) == 2 || st == 5) {
            CD_intr.sync = 2;
            COPY8(result, CD_result_sync);
            return st;
        }
        if (mode)
            return 0;
    }
}

/* CD_ready */
int CD_ready(int mode, u_char *result)
{
    int st;

    set_alarm(str_CD_ready);
    while (1) {
        if (get_alarm())
            return -1;
        if (CheckCallback())
            callback();
        if ((st = CD_intr.c)) {
            CD_intr.c = 0;
            COPY8(result, CD_result_end);
            return st;
        }
        if ((st = CD_intr.ready)) {
            CD_intr.ready = 0;
            COPY8(result, CD_result_ready);
            return st;
        }
        if (mode)
            return 0;
    }
}

/* CD_cw */
int CD_cw(u_char com, u_char *param, u_char *result, int async)
{
    int i;

    if (CD_debug > 1)
        printf(str_cd_command, CD_comstr[com]);
    if (CD_com_table[3][com] && param == 0) {
        if (CD_debug > 0)
            printf(str_cd_no_param, CD_comstr[com]);
        return -2;
    }
    CD_sync(0, 0);
    if (com == 2)
        for (i = 0; i < 4; i++)
            CD_pos[i] = param[i];
    if (com == 14)
        CD_mode = param[0];
    CD_intr.sync = 0;
    if (CD_com_table[1][com])
        CD_intr.ready = 0;
    *CDREG0 = 0;
    for (i = 0; i < CD_com_table[3][com]; i++)
        *CDREG2 = param[i];
    CD_com = com;
    *CDREG1 = com;
    if (async)
        return 0;
    set_alarm(str_CD_cw);
    while (CD_intr.sync == 0) {
        if (get_alarm())
            return -1;
        if (CheckCallback())
            callback();
    }
    COPY8(result, CD_result_sync);
    return CD_intr.sync == 5 ? -1 : 0;
}

/* CD_vol */
inline int CD_vol(u_char *vol)
{
    *CDREG0 = 2;
    *CDREG2 = vol[0];
    *CDREG3 = vol[1];
    *CDREG0 = 3;
    *CDREG1 = vol[2];
    *CDREG2 = vol[3];
    *CDREG3 = 0x20;
    return 0;
}

/* CD_flush */
inline void CD_flush(void)
{
    *CDREG0 = 1;
    while (*CDREG3 & 7) {
        *CDREG0 = 1;
        *CDREG3 = 7;
        *CDREG2 = 7;
    }
    CD_intr.ready = CD_intr.c = 0;
    CD_intr.sync = 2;
    *CDREG0 = 0;
    *CDREG3 = 0;
    *cd_COM_DELAY = 0x1325;
}

/* CD_initvol */
int CD_initvol(void)
{
    u_char vol[4];

    if (cd_SPU_reg[0x1B8 / 2] == 0 && cd_SPU_reg[0x1BA / 2] == 0) {
        cd_SPU_reg[0x180 / 2] = 0x3FFF;
        cd_SPU_reg[0x182 / 2] = 0x3FFF;
    }
    cd_SPU_reg[0x1B0 / 2] = 0x3FFF;
    cd_SPU_reg[0x1B2 / 2] = 0x3FFF;
    cd_SPU_reg[0x1AA / 2] = 0xC001;
    vol[0] = vol[2] = 0x80;
    vol[1] = vol[3] = 0;
    CD_vol(vol);
    return 0;
}

/* CD_initintr */
inline void CD_initintr(void)
{
    CD_cbready = 0;
    CD_cbsync = 0;
    CD_status1 = 0;
    CD_status = 0;
    ResetCallback();
    InterruptCallback(2, callback);
}

/* CD_init */
int CD_init(void)
{
    puts(str_CD_init);
    printf(str_CD_init_addr, &CD_info);
    CD_com = 0;
    CD_mode = 0;
    CD_initintr();
    CD_flush();
    CD_cw(1, 0, 0, 0);
    if (CD_status & 0x10)
        CD_cw(1, 0, 0, 0);
    if (CD_cw(10, 0, 0, 0))
        return -1;
    if (CD_cw(12, 0, 0, 0))
        return -1;
    if (CD_sync(0, 0) != 2)
        return -1;
    return 0;
}

/* CD_datasync */
int CD_datasync(int mode)
{
    set_alarm(str_CD_datasync);
    for (;;) {
        if (get_alarm())
            return -1;
        if (*D3_CHCR & 0x1000000) {
            if (mode)
                return 1;
        } else
            return 0;
    }
}

/* CD_getsector */
int CD_getsector(void *madr, int size)
{
    *CDREG0 = 0;
    *CDREG3 = 0x80;
    *cd_CDROM_DELAY = 0x20943;
    *cd_COM_DELAY = 0x1323;
    *cd_DPCR |= 0x8000;
    *D3_MADR = (int)madr;
    *D3_BCR = size | 0x10000;
    do
        ;
    while (!(*CDREG0 & 0x40));
    *D3_CHCR = 0x11000000;
    while (*D3_CHCR & 0x1000000)
        ;
    *cd_COM_DELAY = 0x1325;
    return 0;
}

/* CD_getsector2 */
int CD_getsector2(void *madr, int size)
{
    volatile int dummy;

    *CDREG0 = 0;
    *CDREG3 = 0x80;
    *cd_CDROM_DELAY = 0x21020843;
    *cd_COM_DELAY = 0x1325;
    *cd_DPCR |= 0x8000;
    *D3_MADR = (int)madr;
    *D3_BCR = size | 0x10000;
    while (!(*CDREG0 & 0x40))
        ;
    *D3_CHCR = 0x11400100;
    dummy = *D3_CHCR;
    return 0;
}

/* CD_set_test_parmnum */
void CD_set_test_parmnum(int n)
{
    CD_test_parmnum = n;
}
