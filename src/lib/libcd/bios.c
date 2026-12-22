/* libcd bios.c: driver of the CD-ROM controller: sends commands, takes the interrupts
   with their results, moves sectors to RAM. */

#include "lib.h"
#include "libcd/libcd_int.h"
#include "psyq/libetc.h"
#include "psyq/stdio.h"

/* results of the last interrupts (CdlComplete ...), 0 = none */
typedef struct {
    u_char sync;  /* 0x0 of the command */
    u_char ready; /* 0x1 data ready or error */
    u_char c;     /* 0x2 data end */
} CD_INTR;

/* time limit of a wait loop */
typedef struct {
    int time;   /* 0x0 end, in vertical blanks */
    int count;  /* 0x4 loops, if there are no vertical blanks */
    char *name; /* 0x8 function for the message */
} CD_ALARM;

/* registers */
extern volatile u_char *CDREG0; /* index, status */
extern volatile u_char *CDREG1;
extern volatile u_char *CDREG2;
extern volatile u_char *CDREG3;
extern volatile int *cd_COM_DELAY;
extern volatile int *cd_CDROM_DELAY;
extern volatile u_short *cd_SPU_reg; /* index SPU_* */
extern volatile int *cd_DPCR;
extern volatile int *D3_MADR; /* DMA: CD-ROM */
extern volatile int *D3_BCR;
extern volatile int *D3_CHCR;

/* SPU registers as index of cd_SPU_reg */
#define SPU_MVOLL (0x180 / 2)
#define SPU_MVOLR (0x182 / 2)
#define SPU_CNT (0x1AA / 2)
#define SPU_CD_VOLL (0x1B0 / 2)
#define SPU_CD_VOLR (0x1B2 / 2)
#define SPU_CUR_VOLL (0x1B8 / 2)
#define SPU_CUR_VOLR (0x1BA / 2)

extern int CD_info; /* only its address is printed */
extern volatile CD_INTR CD_intr;
extern CD_ALARM CD_alarm;
extern u_char CD_result_sync[8]; /* result bytes for the members of CD_intr */
extern u_char CD_result_ready[8];
extern u_char CD_result_end[8];
/* by command: [0] a second interrupt (complete) follows, [1] clears
   CD_intr.ready, [2] the first interrupt carries the status, [3] number of
   parameters */
extern int CD_com_table[4][32];
extern int CD_test_parmnum; /* CD_com_table[3][0x19]: the test command */

/* The strings of the tables CD_comstr and CD_intstr, which are in the data
   section (asm/data) and hold the addresses */
const char str_CdlReadS[] = "CdlReadS";
const char str_CdlSeekP[] = "CdlSeekP";
const char str_CdlSeekL[] = "CdlSeekL";
const char str_CdlGetTD[] = "CdlGetTD";
const char str_CdlGetTN[] = "CdlGetTN";
const char str_CdlGetlocP[] = "CdlGetlocP";
const char str_CdlGetlocL[] = "CdlGetlocL";
const char str_none[] = "?";
const char str_CdlSetmode[] = "CdlSetmode";
const char str_CdlSetfilter[] = "CdlSetfilter";
const char str_CdlDemute[] = "CdlDemute";
const char str_CdlMute[] = "CdlMute";
const char str_CdlReset[] = "CdlReset";
const char str_CdlPause[] = "CdlPause";
const char str_CdlStop[] = "CdlStop";
const char str_CdlStandby[] = "CdlStandby";
const char str_CdlReadN[] = "CdlReadN";
const char str_CdlBackward[] = "CdlBackward";
const char str_CdlForward[] = "CdlForward";
const char str_CdlPlay[] = "CdlPlay";
const char str_CdlSetloc[] = "CdlSetloc";
const char str_CdlNop[] = "CdlNop";
const char str_CdlSync[] = "CdlSync";
const char str_DiskError[] = "DiskError";
const char str_DataEnd[] = "DataEnd";
const char str_Acknowledge[] = "Acknowledge";
const char str_Complete[] = "Complete";
const char str_DataReady[] = "DataReady";
const char str_NoIntr[] = "NoIntr";

int getintr(void);

/* results of getintr */
#define INTR_SYNC 2  /* a command has ended */
#define INTR_READY 4 /* data ready, data end or error */

/* status bits that make a command fail; 0x08 has no name in libcd.h */
#define STAT_ERRORS (CdlStatError | CdlStatSeekError | 0x08 | CdlStatShellOpen)

/* copies 8 result bytes, unless d is 0 */
#define COPY8(d, s) \
    { \
        u_char *_d = (u_char *)(d), *_s = (u_char *)(s); \
        int _n; \
        if (_d) \
            for (_n = 7; _n != -1; _n--) \
                *_d++ = *_s++; \
    }

/* starts the time limit of a wait loop: 16 seconds */
static inline void set_alarm(char *name)
{
    CD_alarm.time = VSync(-1) + 960;
    CD_alarm.count = 0;
    CD_alarm.name = name;
}

/* -1 and a message if the time is over, else 0 */
static inline int get_alarm(void)
{
    if (CD_alarm.time < VSync(-1) || CD_alarm.count++ > 0x3C0000) {
        puts("CD timeout: ");
        printf("%s:(%s) Sync=%s, Ready=%s\n", CD_alarm.name, CD_comstr[CD_com],
               CD_intstr[CD_intr.sync], CD_intstr[CD_intr.ready]);
        CD_flush();
        return -1;
    }
    return 0;
}

/* interrupt handler: takes all results and calls the callbacks of the user */
static inline void callback(void)
{
    u_char old = *CDREG0 & 3;
    int intr;

    while ((intr = getintr())) {
        if ((intr & INTR_READY) && CD_cbready)
            CD_cbready(CD_intr.ready, CD_result_ready);
        if ((intr & INTR_SYNC) && CD_cbsync)
            CD_cbsync(CD_intr.sync, CD_result_sync);
    }
    *CDREG0 = old;
}

/* Takes one interrupt of the drive: stores its result bytes and code in
   CD_result_* and CD_intr. Returns INTR_* bits, 0 if there was none; 1 for an
   acknowledge that a second interrupt follows. */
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
    if (intr != CdlAcknowledge || CD_com_table[2][CD_com]) {
        if (!(CD_status & CdlStatShellOpen) && (result[0] & CdlStatShellOpen))
            CD_nopen++;
        CD_status = result[0];
        CD_status1 = result[1];
        err = CD_status & STAT_ERRORS;
    }
    if (intr == CdlDiskError) {
        if (CD_debug > 2)
            printf("DiskError: ");
        if (CD_debug > 2)
            printf("com=%s,code=(%02x:%02x)\n", CD_comstr[CD_com], CD_status, CD_status1);
    }
    switch (intr) {
    case CdlAcknowledge:
        if (err) {
            CD_intr.sync = CdlDiskError;
            COPY8(CD_result_sync, result);
            return INTR_SYNC;
        }
        if (CD_com_table[0][CD_com]) {
            CD_intr.sync = CdlAcknowledge;
            COPY8(CD_result_sync, result);
            return 1;
        }
        CD_intr.sync = CdlComplete;
        COPY8(CD_result_sync, result);
        return INTR_SYNC;
    case CdlComplete:
        CD_intr.sync = err ? CdlDiskError : CdlComplete;
        COPY8(CD_result_sync, result);
        return INTR_SYNC;
    case CdlDataReady:
        if (err && i == 1)
            err = 0;
        CD_intr.ready = err ? CdlDiskError : CdlDataReady;
        COPY8(CD_result_ready, result);
        *CDREG0 = 0;
        *CDREG3 = 0;
        return INTR_READY;
    case CdlDataEnd:
        CD_intr.ready = CD_intr.c = CdlDataEnd;
        COPY8(CD_result_end, result);
        COPY8(CD_result_ready, result);
        return INTR_READY;
    case CdlDiskError:
        CD_intr.sync = CD_intr.ready = CdlDiskError;
        COPY8(CD_result_sync, result);
        COPY8(CD_result_ready, result);
        return INTR_SYNC | INTR_READY;
    default:
        puts("CDROM: unknown intr");
        printf("(%d)\n", intr);
        return 0;
    }
}

/* Waits for the end of the last command (mode 0) or only asks. Returns
   CdlComplete or CdlDiskError, 0 if it still runs, -1 after a timeout. */
int CD_sync(int mode, u_char *result)
{
    int st;

    set_alarm("CD_sync");
    while (1) {
        if (get_alarm())
            return -1;
        if (CheckCallback())
            callback();
        if ((st = CD_intr.sync) == CdlComplete || st == CdlDiskError) {
            CD_intr.sync = CdlComplete;
            COPY8(result, CD_result_sync);
            return st;
        }
        if (mode)
            return 0;
    }
}

/* The same for data: returns CdlDataReady, CdlDataEnd or CdlDiskError, 0 if nothing
   has come yet, -1 after a timeout */
int CD_ready(int mode, u_char *result)
{
    int st;

    set_alarm("CD_ready");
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

/* Sends a command and, unless async, waits for its first interrupt. Returns 0,
   -1 for an error or a timeout, -2 if the parameters are missing. */
int CD_cw(u_char com, u_char *param, u_char *result, int async)
{
    int i;

    if (CD_debug > 1)
        printf("%s...\n", CD_comstr[com]);
    if (CD_com_table[3][com] && param == 0) {
        if (CD_debug > 0)
            printf("%s: no param\n", CD_comstr[com]);
        return -2;
    }
    CD_sync(0, 0);
    if (com == CdlSetloc)
        for (i = 0; i < 4; i++)
            CD_pos[i] = param[i];
    if (com == CdlSetmode)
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
    set_alarm("CD_cw");
    while (CD_intr.sync == 0) {
        if (get_alarm())
            return -1;
        if (CheckCallback())
            callback();
    }
    COPY8(result, CD_result_sync);
    return CD_intr.sync == CdlDiskError ? -1 : 0;
}

/* volume of the CD input; vol is a CdlATV */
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

/* drops all interrupts of the drive that wait */
inline void CD_flush(void)
{
    *CDREG0 = 1;
    while (*CDREG3 & 7) {
        *CDREG0 = 1;
        *CDREG3 = 7;
        *CDREG2 = 7;
    }
    CD_intr.ready = CD_intr.c = 0;
    CD_intr.sync = CdlComplete;
    *CDREG0 = 0;
    *CDREG3 = 0;
    *cd_COM_DELAY = 0x1325;
}

/* Sets the volumes for CD sound; the main volume only if it is 0 now */
int CD_initvol(void)
{
    u_char vol[4];

    if (cd_SPU_reg[SPU_CUR_VOLL] == 0 && cd_SPU_reg[SPU_CUR_VOLR] == 0) {
        cd_SPU_reg[SPU_MVOLL] = 0x3FFF;
        cd_SPU_reg[SPU_MVOLR] = 0x3FFF;
    }
    cd_SPU_reg[SPU_CD_VOLL] = 0x3FFF;
    cd_SPU_reg[SPU_CD_VOLR] = 0x3FFF;
    cd_SPU_reg[SPU_CNT] = 0xC001; /* on, not muted, with CD sound */
    vol[0] = vol[2] = 0x80;
    vol[1] = vol[3] = 0;
    CD_vol(vol);
    return 0;
}

/* clears the callbacks and installs the interrupt handler */
inline void CD_initintr(void)
{
    CD_cbready = 0;
    CD_cbsync = 0;
    CD_status1 = 0;
    CD_status = 0;
    ResetCallback();
    InterruptCallback(INT_CDROM, callback);
}

const char CD_rcsid[] = "$Id: bios.c,v 1.86 1997/03/28 07:42:42 makoto Exp yos $";

/* Resets the drive and switches its sound on. Returns 0 or -1. */
int CD_init(void)
{
    puts("CD_init:");
    printf("addr=%08x\n", &CD_info);
    CD_com = 0;
    CD_mode = 0;
    CD_initintr();
    CD_flush();
    CD_cw(CdlNop, 0, 0, 0);
    if (CD_status & CdlStatShellOpen)
        CD_cw(CdlNop, 0, 0, 0);
    if (CD_cw(CdlReset, 0, 0, 0))
        return -1;
    if (CD_cw(CdlDemute, 0, 0, 0))
        return -1;
    if (CD_sync(0, 0) != CdlComplete)
        return -1;
    return 0;
}

/* Waits for the end of the DMA (mode 0) or asks: 1 = still running, 0 = done, -1
   after a timeout */
int CD_datasync(int mode)
{
    set_alarm("CD_datasync");
    for (;;) {
        if (get_alarm())
            return -1;
        if (*D3_CHCR & DMA_BUSY) {
            if (mode)
                return 1;
        } else
            return 0;
    }
}

/* Moves size words from the sector buffer of the drive to madr and waits */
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
    while (!(*CDREG0 & 0x40)); /* until there are data */
    *D3_CHCR = CD_DMA_START;
    while (*D3_CHCR & DMA_BUSY)
        ;
    *cd_COM_DELAY = 0x1325;
    return 0;
}

/* The same without waiting: the CPU gets the bus during the transfer */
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
    *D3_CHCR = CD_DMA_START_SHARED;
    dummy = *D3_CHCR;
    return 0;
}

/* number of parameters of the test command */
void CD_set_test_parmnum(int n)
{
    CD_test_parmnum = n;
}
