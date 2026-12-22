/* libcd cdread.c: CdRead, reading of sectors in the background */

#include "lib.h"
#include "libcd/libcd_int.h"
#include "psyq/libetc.h"
#include "psyq/stdio.h"

/* state of CdRead */
typedef struct {
    int nsec;         /* 0x00 sectors to read */
    u_long *addr;     /* 0x04 destination */
    u_long *buf;      /* 0x08 current destination */
    int mode;         /* 0x0C */
    int size;         /* 0x10 sector size in words */
    int rcnt;         /* 0x14 sectors left; < 0: error, read again */
    int ctime;        /* 0x18 time (vertical blanks) of the last sector ... */
    int stime;        /* 0x1C ... and of the start */
    int pos;          /* 0x20 expected position */
    int done;         /* 0x24 1: all read, the final CdlPause runs */
    CdlCB old_sync;   /* 0x28 callbacks of the program */
    CdlCB old_ready;  /* 0x2C */
    void *old_data;   /* 0x30 */
    u_char *result;   /* 0x34 result bytes of the last sector */
} CD_READ;
extern volatile CD_READ CD_read;

/* limits in vertical blanks */
#define READ_TIMEOUT 1200  /* for all sectors, starts again when the cover was open */
#define SECTOR_TIMEOUT 60
#define PAUSE_TIMEOUT 120

void cb_read(u_char intr, u_char *result);
void cb_data(void);
int cd_read_retry(int retry);

/* sync callback of the CdlPause at the end of a read */
inline void cb_pause(void)
{
    CdSyncCallback(CD_read.old_sync);
    CD_read.done = 0;
}

/* ready callback: takes one sector, or starts again after an error */
void cb_read(u_char intr, u_char *result)
{
    u_long header[3];

    CD_read.result = result;
    if (intr == CdlDataReady) {
        if (CD_read.rcnt > 0) {
            if (CD_read.size == 2048 / 4) {
                if (CD_read_mode & CD_READ_INTR) {
                    CdDataCallback(0);
                    CdGetSector2(header, 3);
                    CdDataSync(0);
                    CdDataCallback(cb_data);
                } else {
                    CdGetSector(header, 3);
                }
                if (CdPosToInt((CdlLOC *)header) != CD_read.pos) {
                    puts("CdRead: sector error\n");
                    CD_read.rcnt = -1;
                }
            }
            if (CD_read_mode & CD_READ_INTR) {
                CdGetSector2(CD_read.buf, CD_read.size);
            } else {
                CdGetSector(CD_read.buf, CD_read.size);
                CD_read.buf += CD_read.size;
                CD_read.rcnt -= 1;
                CD_read.pos += 1;
            }
        }
    } else {
        CD_read.rcnt = -1;
    }
    CD_read.ctime = VSync(-1);
    if (CD_read.rcnt < 0) {
        cd_read_retry(1);
    }
    if (VSync(-1) > CD_read.stime + READ_TIMEOUT) {
        CD_read.rcnt = -1;
    }
    if (CD_read.rcnt == 0 || VSync(-1) > CD_read.stime + READ_TIMEOUT) {
        CdReadyCallback(CD_read.old_ready);
        if (CD_read_mode & CD_READ_INTR) {
            CdDataCallback(CD_read.old_data);
        }
        CdSyncCallback((CdlCB)cb_pause);
        CdControlF(CdlPause, 0);
        CD_read.done = 1;
        if (CD_cbread) {
            CD_cbread(CD_read.rcnt == 0 ? CdlComplete : CdlDiskError, result);
        }
    }
}

/* DMA callback of the mode CD_READ_INTR: the sector is in RAM */
void cb_data(void)
{
    CD_read.buf += CD_read.size;
    CD_read.rcnt -= 1;
    CD_read.pos += 1;
    if (CD_read.rcnt == 0) {
        CdReadyCallback(CD_read.old_ready);
        if (CD_read_mode & CD_READ_INTR) {
            CdDataCallback(CD_read.old_data);
        }
        CdSyncCallback((CdlCB)cb_pause);
        CdControlF(CdlPause, 0);
        CD_read.done = 1;
        if (CD_cbread) {
            CD_cbread(CdlComplete, CD_read.result);
        }
    }
}

/* Starts the read, or starts it again from the beginning (retry 1). Returns the
   number of sectors to read or -1. */
int cd_read_retry(int retry)
{
    u_char param[4];
    u_char mode;

    CdSyncCallback(0);
    CdReadyCallback(0);
    if (CD_read_mode & CD_READ_INTR) {
        CdDataCallback(0);
    }
    if (CdStatus() & CdlStatShellOpen) {
        if ((VSync(-1) & 0x3F) == 0) {
            puts("CdRead: Shell open...\n");
        }
        CdControlF(CdlNop, 0);
        CD_read.stime = VSync(-1);
        CD_read.rcnt = -1;
        return CD_read.rcnt;
    }
    if (retry) {
        puts("CdRead: retry...\n");
        CdControl(CdlPause, 0, 0);
        if (CdControl(CdlSetloc, (u_char *)CdLastPos(), 0) == 0) {
            return CD_read.rcnt = -1;
        }
    }
    CdFlush();
    mode = CD_read.mode;
    param[0] = mode;
    if (mode != CdMode() || retry) {
        if (CdControl(CdlSetmode, param, 0) == 0) {
            return CD_read.rcnt = -1;
        }
    }
    CD_read.pos = CdPosToInt(CdLastPos());
    CdReadyCallback((CdlCB)cb_read);
    if (CD_read_mode & CD_READ_INTR) {
        CdDataCallback(cb_data);
    }
    CD_read.buf = CD_read.addr;
    CdControlF(CdlReadN, 0);
    CD_read.rcnt = CD_read.nsec;
    CD_read.ctime = VSync(-1);
    return CD_read.rcnt;
}

/* waits for the final CdlPause: 1 if there is none, 0, or -1 after a timeout */
static inline int cd_read_wait(void)
{
    int t;

    if (!CD_read.done) {
        return 1;
    }
    t = VSync(-1);
    while (CD_read.done) {
        if ((u_int)(VSync(-1) - t) > PAUSE_TIMEOUT) {
            cb_pause();
            return -1;
        }
    }
    return 0;
}

/* stops the read that runs */
void CdReadBreak(void)
{
    if (CD_read_mode & CD_READ_INTR) {
        CdDataSync(0);
    }
    CD_read.rcnt = 0;
    if (cd_read_wait()) {
        CdReadyCallback(CD_read.old_ready);
        if (CD_read_mode & CD_READ_INTR) {
            CdDataCallback(CD_read.old_data);
        }
        CdSyncCallback((CdlCB)cb_pause);
        CdControlF(CdlPause, 0);
        CD_read.done = 1;
        cd_read_wait();
    }
}

/* Starts to read sectors from the position of the last CdlSetloc to buf; mode:
   CdlMode*, the sector size bits decide what is stored. Returns 1 if the
   drive accepted it, CdReadSync tells the end. */
int CdRead(int sectors, u_long *buf, int mode)
{
    cd_read_wait();
    CD_read.mode = mode;
    switch (CD_read.mode & (CdlModeSize0 | CdlModeSize1)) {
    case 0:
        CD_read.size = 2048 / 4;
        break;
    case CdlModeSize1:
        CD_read.size = 2340 / 4;
        break;
    default:
        CD_read.size = 2328 / 4;
        break;
    }
    CD_read.mode |= CdlModeSize1;
    CD_read.addr = buf;
    CD_read.nsec = sectors;
    CD_read.old_sync = CdSyncCallback(0);
    CD_read.old_ready = CdReadyCallback(0);
    if (CD_read_mode & CD_READ_INTR) {
        CD_read.old_data = CdDataCallback(0);
    }
    CD_read.stime = VSync(-1);
    if (CdStatus() & (CdlStatRead | CdlStatSeek | CdlStatPlay)) {
        CdControlB(CdlPause, 0, 0);
    }
    return cd_read_retry(0) > 0;
}

/* Waits for the end of the read (mode 0) or asks. Returns the sectors left, -1
   after the time limit. */
int CdReadSync(int mode, u_char *result)
{
    int ret;

    while (1) {
        if (VSync(-1) > CD_read.stime + READ_TIMEOUT) {
            ret = -1;
        } else if (CD_read.rcnt < 0 || VSync(-1) > CD_read.ctime + SECTOR_TIMEOUT) {
            cd_read_retry(1);
            ret = CD_read.nsec;
        } else {
            ret = CD_read.rcnt;
        }
        if (mode || !((CD_read.done && ret == 0) || ret > 0)) {
            CdReady(1, result);
            if (CD_read.done && ret == 0)
                ret = 1;
            return ret;
        }
    }
}

CdlCB CdReadCallback(CdlCB func)
{
    CdlCB old = CD_cbread;
    CD_cbread = func;
    return old;
}

/* mode: 0 or CD_READ_INTR; returns the old one */
int CdReadMode(int mode)
{
    int old = CD_read_mode;
    CD_read_mode = mode;
    return old;
}
