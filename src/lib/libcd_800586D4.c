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

extern CdlCB func_80056108(CdlCB func);              /* CdSyncCallback */
extern CdlCB func_8005611C(CdlCB func);              /* CdReadyCallback */
extern int func_8005626C(u_char com, u_char *param); /* CdControlF */
extern void *func_8005654C(void *func);              /* CdDataCallback */
extern int func_80055F84(void);                      /* CdStatus */
extern int func_80055F94(void);                      /* CdMode */
extern CdlLOC *func_80055FB4(void);                  /* CdLastPos */
extern void func_8005602C(void);                     /* CdFlush */
extern int func_80056130(u_char com, u_char *param, u_char *result); /* CdControl */
extern int func_8005A178(CdlLOC *p);                 /* CdPosToInt */
extern int func_8005A2B4(int mode);                  /* VSync */
extern int func_80057D04(char *s);                   /* puts */
extern int func_800560E8(int mode, u_char *result);  /* CdSync */
extern int func_800563A0(u_char com, u_char *param, u_char *result); /* CdControlB */
extern char D_800113E4[];
extern char D_800113FC[];
void func_80058708(u_char intr, u_char *result);
void func_8005897C(void);
int func_80058A4C(int retry);

/* cb_read: sync callback of CdRead */
inline void func_800586D4(void)
{
    func_80056108(D_8007D4F8.old_sync);
    D_8007D4F8.done = 0;
}


extern int func_8005650C(void *madr, int size);  /* CdGetSector */
extern int func_8005652C(void *madr, int size);  /* CdGetSector2 */
extern int func_80056570(int mode);              /* CdDataSync */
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
                    func_8005654C(0);
                    func_8005652C(header, 3);
                    func_80056570(0);
                    func_8005654C(func_8005897C);
                } else {
                    func_8005650C(header, 3);
                }
                if (func_8005A178((CdlLOC *)header) != D_8007D4F8.pos) {
                    func_80057D04(D_800113CC);
                    D_8007D4F8.rcnt = -1;
                }
            }
            if (D_8007D12C & 1) {
                func_8005652C(D_8007D4F8.buf, D_8007D4F8.size);
            } else {
                func_8005650C(D_8007D4F8.buf, D_8007D4F8.size);
                D_8007D4F8.buf += D_8007D4F8.size;
                D_8007D4F8.rcnt -= 1;
                D_8007D4F8.pos += 1;
            }
        }
    } else {
        D_8007D4F8.rcnt = -1;
    }
    D_8007D4F8.ctime = func_8005A2B4(-1);
    if (D_8007D4F8.rcnt < 0) {
        func_80058A4C(1);
    }
    if (func_8005A2B4(-1) > D_8007D4F8.stime + 1200) {
        D_8007D4F8.rcnt = -1;
    }
    if (D_8007D4F8.rcnt == 0 || func_8005A2B4(-1) > D_8007D4F8.stime + 1200) {
        func_8005611C(D_8007D4F8.old_ready);
        if (D_8007D12C & 1) {
            func_8005654C(D_8007D4F8.old_data);
        }
        func_80056108((CdlCB)func_800586D4);
        func_8005626C(9, 0);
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
        func_8005611C(D_8007D4F8.old_ready);
        if (D_8007D12C & 1) {
            func_8005654C(D_8007D4F8.old_data);
        }
        func_80056108((CdlCB)func_800586D4);
        func_8005626C(9, 0);
        D_8007D4F8.done = 1;
        if (D_8007D128) {
            D_8007D128(2, D_8007D4F8.result);
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_800586D4", D_800113CC);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_800586D4", D_800113E4);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_800586D4", D_800113FC);

#ifdef NON_MATCHING
/* cd_read_retry; error-block register choice lets jump.c cross-jump the paths (19 diffs) */
int func_80058A4C(int retry)
{
    u_char param[4];

    func_80056108(0);
    func_8005611C(0);
    if (D_8007D12C & 1) {
        func_8005654C(0);
    }
    if (func_80055F84() & 0x10) {
        if ((func_8005A2B4(-1) & 0x3F) == 0) {
            func_80057D04(D_800113E4);
        }
        func_8005626C(1, 0);
        D_8007D4F8.stime = func_8005A2B4(-1);
        D_8007D4F8.rcnt = -1;
        return D_8007D4F8.rcnt;
    }
    if (retry) {
        func_80057D04(D_800113FC);
        func_80056130(9, 0, 0);
        if (func_80056130(2, (u_char *)func_80055FB4(), 0) == 0) {
            D_8007D4F8.rcnt = -1;
            return D_8007D4F8.rcnt;
        }
    }
    func_8005602C();
    param[0] = D_8007D4F8.mode;
    if (param[0] != func_80055F94() || retry) {
        if (func_80056130(0xE, param, 0) == 0) {
            D_8007D4F8.rcnt = -1;
            return D_8007D4F8.rcnt;
        }
    }
    D_8007D4F8.pos = func_8005A178(func_80055FB4());
    func_8005611C((CdlCB)func_80058708);
    if (D_8007D12C & 1) {
        func_8005654C(func_8005897C);
    }
    D_8007D4F8.buf = D_8007D4F8.addr;
    func_8005626C(6, 0);
    D_8007D4F8.rcnt = D_8007D4F8.nsec;
    D_8007D4F8.ctime = func_8005A2B4(-1);
    return D_8007D4F8.rcnt;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libcd_800586D4", func_80058A4C);
#endif

static inline int cd_read_wait(void)
{
    int t;

    if (!D_8007D4F8.done) {
        return 1;
    }
    t = func_8005A2B4(-1);
    while (D_8007D4F8.done) {
        if ((u_int)(func_8005A2B4(-1) - t) > 120) {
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
        func_80056570(0);
    }
    D_8007D4F8.rcnt = 0;
    if (cd_read_wait()) {
        func_8005611C(D_8007D4F8.old_ready);
        if (D_8007D12C & 1) {
            func_8005654C(D_8007D4F8.old_data);
        }
        func_80056108((CdlCB)func_800586D4);
        func_8005626C(9, 0);
        D_8007D4F8.done = 1;
        cd_read_wait();
    }
}

#ifdef NON_MATCHING
/* CdRead; only delay-slot filling differs (13 diffs): the original leaves the volatile done store out of the j slot */
int func_80058DD4(int sectors, u_long *buf, int mode)
{
    int t;

    if (D_8007D4F8.done) {
        t = func_8005A2B4(-1);
        while (D_8007D4F8.done) {
            if ((u_int)(func_8005A2B4(-1) - t) > 120) {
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
    D_8007D4F8.old_sync = func_80056108(0);
    D_8007D4F8.old_ready = func_8005611C(0);
    if (D_8007D12C & 1) {
        D_8007D4F8.old_data = func_8005654C(0);
    }
    D_8007D4F8.stime = func_8005A2B4(-1);
    if (func_80055F84() & 0xE0) {
        func_800563A0(9, 0, 0);
    }
    return func_80058A4C(0) > 0;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libcd_800586D4", func_80058DD4);
#endif

#ifdef NON_MATCHING
/* CdReadSync; the original reuses the in-loop &done register after the loop (register allocation diffs) */
int func_80058F70(int mode, u_char *result)
{
    int ret;

    do {
        if (func_8005A2B4(-1) > D_8007D4F8.stime + 1200) {
            ret = -1;
        } else if (D_8007D4F8.rcnt < 0 || func_8005A2B4(-1) > D_8007D4F8.ctime + 60) {
            func_80058A4C(1);
            ret = D_8007D4F8.nsec;
        } else {
            ret = D_8007D4F8.rcnt;
        }
        if (mode) {
            break;
        }
    } while ((D_8007D4F8.done && ret == 0) || ret > 0);
    func_800560E8(1, result);
    if (D_8007D4F8.done && ret == 0) {
        ret = 1;
    }
    return ret;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libcd_800586D4", func_80058F70);
#endif

/* CdReadCallback */
CdlCB func_80059074(CdlCB func)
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
