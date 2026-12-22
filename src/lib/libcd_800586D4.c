#include "lib.h"

/* libcd cdread.c */

typedef void (*CdlCB)(u_char, u_char *);

typedef struct {
    u_char minute;
    u_char second;
    u_char sector;
    u_char track;
} CdlLOC;

extern CdlCB CD_cbread; /* CdRead callback */
extern int CD_read_mode;   /* CdRead mode flags */

/* cdread.c static state */
typedef struct {
    int nsec;         /* 0x00 sectors to read */
    u_long *addr;     /* 0x04 destination */
    u_long *buf;      /* 0x08 current destination */
    int mode;         /* 0x0C */
    int size;         /* 0x10 sector size in words */
    int rcnt;         /* 0x14 sectors left; < 0 on error */
    int ctime;        /* 0x18 */
    int stime;        /* 0x1C */
    int pos;          /* 0x20 */
    int done;         /* 0x24 */
    CdlCB old_sync;   /* 0x28 */
    CdlCB old_ready;  /* 0x2C */
    void *old_data;   /* 0x30 */
    u_char *result;   /* 0x34 */
} CD_READ;
extern volatile CD_READ CD_read;

extern CdlCB CdSyncCallback(CdlCB func);              /* CdSyncCallback */
extern CdlCB CdReadyCallback(CdlCB func);              /* CdReadyCallback */
extern int CdControlF(u_char com, u_char *param); /* CdControlF */
extern void *CdDataCallback(void *func);              /* CdDataCallback */
extern int CdStatus(void);                      /* CdStatus */
extern int CdMode(void);                      /* CdMode */
extern CdlLOC *CdLastPos(void);                  /* CdLastPos */
extern void CdFlush(void);                     /* CdFlush */
extern int CdControl(u_char com, u_char *param, u_char *result); /* CdControl */
extern int CdPosToInt(CdlLOC *p);                 /* CdPosToInt */
extern int VSync(int mode);                  /* VSync */
extern void puts(char *s);                   /* puts */
extern int CdReady(int mode, u_char *result);  /* CdSync */
extern int CdControlB(u_char com, u_char *param, u_char *result); /* CdControlB */
extern char str_CdRead_shell_open[];
extern char str_CdRead_retry[];
void cb_read(u_char intr, u_char *result);
void cb_data(void);
int cd_read_retry(int retry);

/* cb_read: sync callback of CdRead */
inline void cb_pause(void)
{
    CdSyncCallback(CD_read.old_sync);
    CD_read.done = 0;
}


extern int CdGetSector(void *madr, int size);  /* CdGetSector */
extern int CdGetSector2(void *madr, int size);  /* CdGetSector2 */
extern int CdDataSync(int mode);              /* CdDataSync */
extern char str_CdRead_sector_error[];

/* cb_read: ready callback of CdRead */
void cb_read(u_char intr, u_char *result)
{
    u_long header[3];

    CD_read.result = result;
    if (intr == 1) {
        if (CD_read.rcnt > 0) {
            if (CD_read.size == 0x200) {
                if (CD_read_mode & 1) {
                    CdDataCallback(0);
                    CdGetSector2(header, 3);
                    CdDataSync(0);
                    CdDataCallback(cb_data);
                } else {
                    CdGetSector(header, 3);
                }
                if (CdPosToInt((CdlLOC *)header) != CD_read.pos) {
                    puts(str_CdRead_sector_error);
                    CD_read.rcnt = -1;
                }
            }
            if (CD_read_mode & 1) {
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
    if (VSync(-1) > CD_read.stime + 1200) {
        CD_read.rcnt = -1;
    }
    if (CD_read.rcnt == 0 || VSync(-1) > CD_read.stime + 1200) {
        CdReadyCallback(CD_read.old_ready);
        if (CD_read_mode & 1) {
            CdDataCallback(CD_read.old_data);
        }
        CdSyncCallback((CdlCB)cb_pause);
        CdControlF(9, 0);
        CD_read.done = 1;
        if (CD_cbread) {
            CD_cbread(CD_read.rcnt == 0 ? 2 : 5, result);
        }
    }
}

/* cb_data: data-ready callback of CdRead */
void cb_data(void)
{
    CD_read.buf += CD_read.size;
    CD_read.rcnt -= 1;
    CD_read.pos += 1;
    if (CD_read.rcnt == 0) {
        CdReadyCallback(CD_read.old_ready);
        if (CD_read_mode & 1) {
            CdDataCallback(CD_read.old_data);
        }
        CdSyncCallback((CdlCB)cb_pause);
        CdControlF(9, 0);
        CD_read.done = 1;
        if (CD_cbread) {
            CD_cbread(2, CD_read.result);
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_800586D4", str_CdRead_sector_error);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_800586D4", str_CdRead_shell_open);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_800586D4", str_CdRead_retry);

int cd_read_retry(int retry)
{
    u_char param[4];
    u_char mode;

    CdSyncCallback(0);
    CdReadyCallback(0);
    if (CD_read_mode & 1) {
        CdDataCallback(0);
    }
    if (CdStatus() & 0x10) {
        if ((VSync(-1) & 0x3F) == 0) {
            puts(str_CdRead_shell_open);
        }
        CdControlF(1, 0);
        CD_read.stime = VSync(-1);
        CD_read.rcnt = -1;
        return CD_read.rcnt;
    }
    if (retry) {
        puts(str_CdRead_retry);
        CdControl(9, 0, 0);
        if (CdControl(2, (u_char *)CdLastPos(), 0) == 0) {
            return CD_read.rcnt = -1;
        }
    }
    CdFlush();
    mode = CD_read.mode;
    param[0] = mode;
    if (mode != CdMode() || retry) {
        if (CdControl(0xE, param, 0) == 0) {
            return CD_read.rcnt = -1;
        }
    }
    CD_read.pos = CdPosToInt(CdLastPos());
    CdReadyCallback((CdlCB)cb_read);
    if (CD_read_mode & 1) {
        CdDataCallback(cb_data);
    }
    CD_read.buf = CD_read.addr;
    CdControlF(6, 0);
    CD_read.rcnt = CD_read.nsec;
    CD_read.ctime = VSync(-1);
    return CD_read.rcnt;
}

static inline int cd_read_wait(void)
{
    int t;

    if (!CD_read.done) {
        return 1;
    }
    t = VSync(-1);
    while (CD_read.done) {
        if ((u_int)(VSync(-1) - t) > 120) {
            cb_pause();
            return -1;
        }
    }
    return 0;
}

/* CdReadBreak?; only diff is the toolchain gap: ASPSX leaves the volatile done store after the jal noreorder block out of the j slot, GNU as -O2 fills it (as in CdRead) */
void CdReadBreak(void)
{
    if (CD_read_mode & 1) {
        CdDataSync(0);
    }
    CD_read.rcnt = 0;
    if (cd_read_wait()) {
        CdReadyCallback(CD_read.old_ready);
        if (CD_read_mode & 1) {
            CdDataCallback(CD_read.old_data);
        }
        CdSyncCallback((CdlCB)cb_pause);
        CdControlF(9, 0);
        CD_read.done = 1;
        cd_read_wait();
    }
}

/* CdRead; only delay-slot filling differs (13 diffs): the original leaves the volatile done store out of the j slot */
int CdRead(int sectors, u_long *buf, int mode)
{
    int t;

    if (CD_read.done) {
        t = VSync(-1);
        while (CD_read.done) {
            if ((u_int)(VSync(-1) - t) > 120) {
                cb_pause();
                break;
            }
        }
    }
    CD_read.mode = mode;
    switch (CD_read.mode & 0x30) {
    case 0:
        CD_read.size = 0x200;
        break;
    case 0x20:
        CD_read.size = 0x249;
        break;
    default:
        CD_read.size = 0x246;
        break;
    }
    CD_read.mode |= 0x20;
    CD_read.addr = buf;
    CD_read.nsec = sectors;
    CD_read.old_sync = CdSyncCallback(0);
    CD_read.old_ready = CdReadyCallback(0);
    if (CD_read_mode & 1) {
        CD_read.old_data = CdDataCallback(0);
    }
    CD_read.stime = VSync(-1);
    if (CdStatus() & 0xE0) {
        CdControlB(9, 0, 0);
    }
    return cd_read_retry(0) > 0;
}

int CdReadSync(int mode, u_char *result)
{
    int ret;

    while (1) {
        if (VSync(-1) > CD_read.stime + 1200) {
            ret = -1;
        } else if (CD_read.rcnt < 0 || VSync(-1) > CD_read.ctime + 60) {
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

/* CdReadCallback */
CdlCB CdReadCallback(CdlCB func)
{
    CdlCB old = CD_cbread;
    CD_cbread = func;
    return old;
}

/* CdReadMode? */
int CdReadMode(int mode)
{
    int old = CD_read_mode;
    CD_read_mode = mode;
    return old;
}
