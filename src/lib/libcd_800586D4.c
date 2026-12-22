#include "lib.h"

/* libcd cdread.c */

typedef void (*CdlCB)(u_char, u_char *);

typedef struct {
    u_char minute;
    u_char second;
    u_char sector;
    u_char track;
} CdlLOC;

extern CdlCB D_8007D128; /* CdRead callback */
extern int D_8007D12C;   /* CdRead mode flags */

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
extern volatile CD_READ D_8007D4F8;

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
extern char D_800113E4[];
extern char D_800113FC[];
void func_80058708(u_char intr, u_char *result);
void func_8005897C(void);
int func_80058A4C(int retry);

/* cb_read: sync callback of CdRead */
inline void func_800586D4(void)
{
    CdSyncCallback(D_8007D4F8.old_sync);
    D_8007D4F8.done = 0;
}


extern int CdGetSector(void *madr, int size);  /* CdGetSector */
extern int CdGetSector2(void *madr, int size);  /* CdGetSector2 */
extern int CdDataSync(int mode);              /* CdDataSync */
extern char D_800113CC[];

/* cb_read: ready callback of CdRead */
void func_80058708(u_char intr, u_char *result)
{
    u_long header[3];

    D_8007D4F8.result = result;
    if (intr == 1) {
        if (D_8007D4F8.rcnt > 0) {
            if (D_8007D4F8.size == 0x200) {
                if (D_8007D12C & 1) {
                    CdDataCallback(0);
                    CdGetSector2(header, 3);
                    CdDataSync(0);
                    CdDataCallback(func_8005897C);
                } else {
                    CdGetSector(header, 3);
                }
                if (CdPosToInt((CdlLOC *)header) != D_8007D4F8.pos) {
                    puts(D_800113CC);
                    D_8007D4F8.rcnt = -1;
                }
            }
            if (D_8007D12C & 1) {
                CdGetSector2(D_8007D4F8.buf, D_8007D4F8.size);
            } else {
                CdGetSector(D_8007D4F8.buf, D_8007D4F8.size);
                D_8007D4F8.buf += D_8007D4F8.size;
                D_8007D4F8.rcnt -= 1;
                D_8007D4F8.pos += 1;
            }
        }
    } else {
        D_8007D4F8.rcnt = -1;
    }
    D_8007D4F8.ctime = VSync(-1);
    if (D_8007D4F8.rcnt < 0) {
        func_80058A4C(1);
    }
    if (VSync(-1) > D_8007D4F8.stime + 1200) {
        D_8007D4F8.rcnt = -1;
    }
    if (D_8007D4F8.rcnt == 0 || VSync(-1) > D_8007D4F8.stime + 1200) {
        CdReadyCallback(D_8007D4F8.old_ready);
        if (D_8007D12C & 1) {
            CdDataCallback(D_8007D4F8.old_data);
        }
        CdSyncCallback((CdlCB)func_800586D4);
        CdControlF(9, 0);
        D_8007D4F8.done = 1;
        if (D_8007D128) {
            D_8007D128(D_8007D4F8.rcnt == 0 ? 2 : 5, result);
        }
    }
}

/* cb_data: data-ready callback of CdRead */
void func_8005897C(void)
{
    D_8007D4F8.buf += D_8007D4F8.size;
    D_8007D4F8.rcnt -= 1;
    D_8007D4F8.pos += 1;
    if (D_8007D4F8.rcnt == 0) {
        CdReadyCallback(D_8007D4F8.old_ready);
        if (D_8007D12C & 1) {
            CdDataCallback(D_8007D4F8.old_data);
        }
        CdSyncCallback((CdlCB)func_800586D4);
        CdControlF(9, 0);
        D_8007D4F8.done = 1;
        if (D_8007D128) {
            D_8007D128(2, D_8007D4F8.result);
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_800586D4", D_800113CC);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_800586D4", D_800113E4);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_800586D4", D_800113FC);

int func_80058A4C(int retry)
{
    u_char param[4];
    u_char mode;

    CdSyncCallback(0);
    CdReadyCallback(0);
    if (D_8007D12C & 1) {
        CdDataCallback(0);
    }
    if (CdStatus() & 0x10) {
        if ((VSync(-1) & 0x3F) == 0) {
            puts(D_800113E4);
        }
        CdControlF(1, 0);
        D_8007D4F8.stime = VSync(-1);
        D_8007D4F8.rcnt = -1;
        return D_8007D4F8.rcnt;
    }
    if (retry) {
        puts(D_800113FC);
        CdControl(9, 0, 0);
        if (CdControl(2, (u_char *)CdLastPos(), 0) == 0) {
            return D_8007D4F8.rcnt = -1;
        }
    }
    CdFlush();
    mode = D_8007D4F8.mode;
    param[0] = mode;
    if (mode != CdMode() || retry) {
        if (CdControl(0xE, param, 0) == 0) {
            return D_8007D4F8.rcnt = -1;
        }
    }
    D_8007D4F8.pos = CdPosToInt(CdLastPos());
    CdReadyCallback((CdlCB)func_80058708);
    if (D_8007D12C & 1) {
        CdDataCallback(func_8005897C);
    }
    D_8007D4F8.buf = D_8007D4F8.addr;
    CdControlF(6, 0);
    D_8007D4F8.rcnt = D_8007D4F8.nsec;
    D_8007D4F8.ctime = VSync(-1);
    return D_8007D4F8.rcnt;
}

static inline int cd_read_wait(void)
{
    int t;

    if (!D_8007D4F8.done) {
        return 1;
    }
    t = VSync(-1);
    while (D_8007D4F8.done) {
        if ((u_int)(VSync(-1) - t) > 120) {
            func_800586D4();
            return -1;
        }
    }
    return 0;
}

/* CdReadBreak?; only diff is the toolchain gap: ASPSX leaves the volatile done store after the jal noreorder block out of the j slot, GNU as -O2 fills it (as in CdRead) */
void func_80058C34(void)
{
    if (D_8007D12C & 1) {
        CdDataSync(0);
    }
    D_8007D4F8.rcnt = 0;
    if (cd_read_wait()) {
        CdReadyCallback(D_8007D4F8.old_ready);
        if (D_8007D12C & 1) {
            CdDataCallback(D_8007D4F8.old_data);
        }
        CdSyncCallback((CdlCB)func_800586D4);
        CdControlF(9, 0);
        D_8007D4F8.done = 1;
        cd_read_wait();
    }
}

/* CdRead; only delay-slot filling differs (13 diffs): the original leaves the volatile done store out of the j slot */
int CdRead(int sectors, u_long *buf, int mode)
{
    int t;

    if (D_8007D4F8.done) {
        t = VSync(-1);
        while (D_8007D4F8.done) {
            if ((u_int)(VSync(-1) - t) > 120) {
                func_800586D4();
                break;
            }
        }
    }
    D_8007D4F8.mode = mode;
    switch (D_8007D4F8.mode & 0x30) {
    case 0:
        D_8007D4F8.size = 0x200;
        break;
    case 0x20:
        D_8007D4F8.size = 0x249;
        break;
    default:
        D_8007D4F8.size = 0x246;
        break;
    }
    D_8007D4F8.mode |= 0x20;
    D_8007D4F8.addr = buf;
    D_8007D4F8.nsec = sectors;
    D_8007D4F8.old_sync = CdSyncCallback(0);
    D_8007D4F8.old_ready = CdReadyCallback(0);
    if (D_8007D12C & 1) {
        D_8007D4F8.old_data = CdDataCallback(0);
    }
    D_8007D4F8.stime = VSync(-1);
    if (CdStatus() & 0xE0) {
        CdControlB(9, 0, 0);
    }
    return func_80058A4C(0) > 0;
}

int CdReadSync(int mode, u_char *result)
{
    int ret;

    while (1) {
        if (VSync(-1) > D_8007D4F8.stime + 1200) {
            ret = -1;
        } else if (D_8007D4F8.rcnt < 0 || VSync(-1) > D_8007D4F8.ctime + 60) {
            func_80058A4C(1);
            ret = D_8007D4F8.nsec;
        } else {
            ret = D_8007D4F8.rcnt;
        }
        if (mode || !((D_8007D4F8.done && ret == 0) || ret > 0)) {
            CdReady(1, result);
            if (D_8007D4F8.done && ret == 0)
                ret = 1;
            return ret;
        }
    }
}

/* CdReadCallback */
CdlCB CdReadCallback(CdlCB func)
{
    CdlCB old = D_8007D128;
    D_8007D128 = func;
    return old;
}

/* CdReadMode? */
int func_80059088(int mode)
{
    int old = D_8007D12C;
    D_8007D12C = mode;
    return old;
}
