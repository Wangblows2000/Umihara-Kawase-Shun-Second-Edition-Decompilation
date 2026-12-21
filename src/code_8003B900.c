#include "common.h"

typedef struct {
    /* 0x0 */ short unk0;
    /* 0x2 */ short unk2;
    /* 0x4 */ short unk4;
    /* 0x6 */ short unk6;
    /* 0x8 */ unsigned char unk8[8];
} Unk800B5190; /* 0x10 */

extern Unk800B5190 D_800B5190[];
extern short D_800B3170[];
extern unsigned char D_8006AE84[];

short D_8007F4A0;
short D_8007F4A2;
short D_8007F4A4;
short D_8007F4A6;
short D_8007F4A8;
int D_8007F4AC;
int D_8007F4B0;
int D_8007F4B4;
int D_8007F4B8;
int D_8007F4BC;
int D_8007F4C0;
int D_8007F4C4;
int D_8007F4C8;
short D_8007F4CC;

int func_8003C124(void);

typedef struct {
    /* 0x00 */ unsigned char unk0, unk1, unk2, unk3, unk4, unk5;
    /* 0x06 */ unsigned short unk6;
    /* 0x08 */ unsigned char unk8, unk9, unkA;
} Entry12; /* 0xC */

typedef struct {
    /* 0x00 */ char pad0[0x14];
    /* 0x14 */ unsigned char unk14[4];
    /* 0x18 */ int unk18;
    /* 0x1C */ int unk1C;
    /* 0x20 */ char pad20[8];
} StageInfo; /* 0x28 */

typedef struct {
    unsigned char unk0[4];
    int unk4;
    int unk8;
    short unkC;
    short unkE;
    int unk10;
} StageSave; /* 0x14 */

typedef struct {
    /* 0x000 */ StageSave stage[64];
    /* 0x500 */ Entry12 rec[5];
    /* 0x53C */ int unk53C[4];
    /* 0x54C */ int sum;
} SaveData; /* 0x550 */

extern StageInfo D_800696D8[];
extern Entry12 D_800B3130[];
extern char D_8001087C[];
extern unsigned char D_8006ACC4[]; /* 0x100-byte memory card file header */
int func_80050454();

int func_8003BCC4(void);
int func_80050424();
int func_80050444();
int func_80050464();
int func_8003B654();
int func_80050404();
int func_80050494();
int func_800513E4();
int func_80051CE4();

int func_800513E4();
int func_800513F4();
int func_80051404();
void func_8003B900();

static inline void cardA_reset(void)
{
    func_80050404(D_8007F4AC);
    func_80050404(D_8007F4B0);
    func_80050404(D_8007F4B4);
    func_80050404(D_8007F4B8);
}

static inline short cardA_wait(void)
{
    short r;

    do {
        if (func_80050404(D_8007F4AC) == 1) {
            if (!D_8007F4CC) {
                r = 0;
                continue;
            }
        } else if (func_80050404(D_8007F4B0) == 1) {
            r = 1;
            continue;
        } else if (func_80050404(D_8007F4B4) == 1) {
            r = 2;
            continue;
        } else if (func_80050404(D_8007F4B8) != 1) {
            r = -1;
            continue;
        }
        D_8007F4CC = 0;
        r = 3;
    } while (r < 0);
    return r;
}

static inline void cardB_reset(void)
{
    func_80050404(D_8007F4BC);
    func_80050404(D_8007F4C0);
    func_80050404(D_8007F4C4);
    func_80050404(D_8007F4C8);
}

static inline int cardB_wait(void)
{
    for (;;) {
        if (func_80050404(D_8007F4BC) == 1) {
            return 0;
        }
        if (func_80050404(D_8007F4C0) == 1) {
            return 1;
        }
        if (func_80050404(D_8007F4C4) == 1) {
            return 2;
        }
        if (func_80050404(D_8007F4C8) == 1) {
            return 3;
        }
    }
}


struct DIRENTRY {
    char name[20];
    int attr;
    int size;
    struct DIRENTRY *next;
    int head;
    char system[4];
};

typedef struct {
    char magic[4];
    u16 unk4;
    u16 unk6;
    char pad[0x78];
} CardHdr;

char D_8007F2DC[8];
struct DIRENTRY *func_800504A4(char *name, struct DIRENTRY *d);
struct DIRENTRY *func_80050474(struct DIRENTRY *d);
int func_80050884(char *a, char *b, int n);
int func_800507C4(char *a, char *b);
int func_80050434();

static inline unsigned char card_char(unsigned char c)
{
    if ((unsigned char)(c - 0x20) >= 0x5F) {
        return 0;
    }
    return D_8006AE84[c - 0x20];
}

void func_8003B900(void)
{
    struct DIRENTRY de;
    CardHdr hdr;
    short blocks;
    short n;
    short i;
    unsigned char c;
    unsigned char *q;
    int mask;
    int j;
    int fd;

    blocks = 0;
    n = 0;
    if (func_800504A4(D_8007F2DC, &de) == &de) {
        do {
            blocks += (de.size + 0x1FFF) / 0x2000;
            if (func_80050884(de.name, "BISLPS-00643", 12) == 0 && func_800507C4(de.name, "BISLPS-00643") != 0) {
                for (i = 0; i < 8; i++) {
                    c = de.name[12 + i];
                    if (c < 0x20) {
                        break;
                    }
                    D_800B5190[n].unk8[i] = card_char(c);
                }
                for (; i < 8; i++) {
                    D_800B5190[n].unk8[i] = 0;
                }
                D_800B5190[n].unk2 = de.size;
                D_800B5190[n].unk6 = (de.size + 0x1FFF) / 0x2000;
                if (n >= 15) {
                    break;
                }
                n++;
            }
        } while (func_80050474(&de) == &de);
    }
    for (i = 0; i < n; i++) {
        D_800B5190[i].unk0 = 0;
        D_800B5190[i].unk4 = 0;
        fd = func_80050424(func_8003B654(D_800B5190[i].unk8, -1), 1);
        if (fd != -1) {
            if (func_80050434(fd, 0x100, 0) != -1 && func_80050444(fd, &hdr, 0x80) == 0x80) {
                D_800B5190[i].unk0 = hdr.unk4;
                D_800B5190[i].unk4 = (hdr.unk6 >> 8) & 3;
                D_800B3170[i] = hdr.unk6 & 0x400;
            }
            func_80050464(fd);
        }
        if (D_800B3170[i] != 0) {
            q = D_800B5190[i].unk8;
            if ((unsigned char)(q[6] - 0x10) < 8 && (c = q[7]) >= 0x10 && c < 0x18) {
                mask = ((q[6] - 0x10) << 3) + (c - 0x10);
                for (j = 0; j < 6; j++) {
                    if (mask & 0x20) {
                        if (q[j] == 0x62) {
                            q[j] = 0x4F;
                        }
                        if (q[j] == 0x59) {
                            q[j] = 0x5A;
                        }
                    }
                    mask <<= 1;
                }
                q[6] = q[7] = q[8] = 0;
            }
        }
    }
    D_8007F4A4 = blocks;
    D_8007F4A6 = n;
}

int func_8003BCC4(void)
{
    short r;
    short first;

    cardA_reset();
    func_800513E4(0);
    r = cardA_wait();
    D_8007F4A0 = r;
    cardB_reset();
    func_80051404(0);
    cardB_wait();
    cardA_reset();
    func_800513F4(0);
    r = cardA_wait();
    first = r;
    if (first == 0) {
        return 0;
    }
    cardA_reset();
    func_800513E4(0);
    r = cardA_wait();
    cardB_reset();
    func_80051404(0);
    cardB_wait();
    cardA_reset();
    func_800513F4(0);
    r = cardA_wait();
    if (r != first) {
        return -1;
    }
    switch (r) {
    case 1:
    default:
        return 2;
    case 2:
        return 1;
    case 3:
        return 4;
    }
}

int func_8003C124(void)
{
    short r;
    short first;

    cardA_reset();
    func_800513E4(0);
    r = cardA_wait();
    D_8007F4A0 = r;
    cardB_reset();
    func_80051404(0);
    cardB_wait();
    cardA_reset();
    func_800513F4(0);
    r = cardA_wait();
    D_8007F4A6 = 0;
    first = r;
    if (first == 0) {
        func_8003B900();
        return 0;
    }
    cardA_reset();
    func_800513E4(0);
    r = cardA_wait();
    cardB_reset();
    func_80051404(0);
    cardB_wait();
    cardA_reset();
    func_800513F4(0);
    r = cardA_wait();
    if (r != first) {
        return -1;
    }
switch (r) {
    case 1:
    default:
        return 2;
    case 2:
        return 1;
    case 3:
        return 4;
    }
}

short func_8003C590(void)
{
    short r;

    if (!D_8007F4A8) {
        func_80050404(D_8007F4AC);
        func_80050404(D_8007F4B0);
        func_80050404(D_8007F4B4);
        func_80050404(D_8007F4B8);
        func_800513E4(0);
        D_8007F4A8 = 1;
    }
    if (func_80050404(D_8007F4AC) == 1) {
        if (!D_8007F4CC) {
            r = 0;
            goto end;
        }
    } else if (func_80050404(D_8007F4B0) == 1) {
        r = 1;
        goto end;
    } else if (func_80050404(D_8007F4B4) == 1) {
        r = 2;
        goto end;
    } else if (func_80050404(D_8007F4B8) != 1) {
        r = -1;
        goto end;
    }
    D_8007F4CC = 0;
    r = 3;
end:
    if (r >= 0) {
        D_8007F4A8 = 0;
        if (r != D_8007F4A0) {
            D_8007F4A0 = r;
            do {
                D_8007F4A2 = func_8003C124();
            } while (D_8007F4A2 < 0);
        }
    }
    return D_8007F4A2;
}

int func_8003C6A4(void)
{
    short r;
    int t;

    if (D_8007F4A8) {
        do {
            if (func_80050404(D_8007F4AC) == 1) {
                if (!D_8007F4CC) {
                    r = 0;
                    continue;
                }
            } else if (func_80050404(D_8007F4B0) == 1) {
                r = 1;
                continue;
            } else if (func_80050404(D_8007F4B4) == 1) {
                r = 2;
                continue;
            } else if (func_80050404(D_8007F4B8) != 1) {
                r = -1;
                continue;
            }
            D_8007F4CC = 0;
            r = 3;
        } while (r < 0);
    }
    D_8007F4A8 = 0;
    do {
        D_8007F4A2 = func_8003C124();
    } while (D_8007F4A2 < 0);
    if (D_8007F4A2 == 4) {
        t = func_80051CE4(0);
        D_8007F4CC = 1;
        t = t != 1;
    } else {
        t = -1;
    }
    return t;
}

#ifdef NON_MATCHING
/* 17 insns: `flag = 1` before the size clamp fixes the size/flag s3/s4 swap,
 * but cse then uses flag's reg as the shift count (sllv, li s4 too early);
 * orig sets flag after the clamp. Both leftovers are greg priority ties
 * (gccdbg): i r86 17 refs/61 live = 11147 vs the 2nd loop's 0x25 giv 7/13 =
 * 10769 (orig: giv first), and with flag set after the clamp flag r92 9/40 =
 * 6750 vs size r88 14/70 = 6000 (orig: size first, needs 16 refs). One extra
 * loop level around the code from the first read to the ret = 0 test solves
 * both: `do { if (read != 0x100) break; ... } while (0); close(fd);` with
 * flag set after the clamp is a full MATCH (0). Not promoted: bare
 * do/while(0). Loop/type/decl-order/min/inline-helper sweeps: no change.
 * Two separate do/while(0) macros also give 0 (one around `if (n > size)
 * n = size;`, size 16 refs; one around both title loops), but the macro
 * around the title loops breaks the matched func_8003CB48 (22 insns), so it
 * was not shared code and the single enclosing loop is the likelier source.
 * i's 61 live insns are all visible in the target: no hidden copy to find. */
extern char D_800B3110[];
extern unsigned char D_8006ADC4[][2];
int func_80050834();
int func_80050484();

static inline unsigned char card_ord(unsigned char c)
{
    short i;

    for (i = 0; i < 0x5F; i++) {
        if (D_8006AE84[i] == c) {
            return i + 0x20;
        }
    }
    return 0;
}

short func_8003C790(unsigned char *name, short slot)
{
    unsigned char buf[0x100];
    short ret;
    char *p;
    int fd;
    int i;
    int c;
    int size;
    int off;
    int n;
    int len;
    int flag;
    u16 sum;
    u16 *w;
    int j;
    int k;

    if (slot >= D_8007F4A6) {
        return 1;
    }
    p = func_8003B654(name, 1);
    if (p == 0) {
        return 1;
    }
    func_80050834(D_800B3110, p);
    p = func_8003B654(D_800B5190[slot].unk8, D_800B3170[slot]);
    if (p == 0) {
        return 1;
    }
ret = func_80050484(p, D_800B3110) != 1;
    if (ret) {
        return ret;
    }
    fd = func_80050424(D_800B3110, 3);
    if (fd == -1) {
        return 1;
    }
    ret = 1;
    if (func_80050444(fd, buf, 0x100) == 0x100) {
        for (i = 0; i < 8; i++) {
            c = card_ord(name[i]);
            if (c < 0x20) {
                break;
            }
            buf[0x24 + i * 2] = D_8006ADC4[c - 0x20][0];
            buf[0x25 + i * 2] = D_8006ADC4[c - 0x20][1];
        }
        for (; i < 8; i++) {
            buf[0x24 + i * 2] = D_8006ADC4[0][0];
            buf[0x25 + i * 2] = D_8006ADC4[0][1];
        }
        if (func_80050434(fd, 0, 0) != -1 && func_80050454(fd, buf, 0x100) == 0x100) {
            size = 0x80;
            sum = 0;
            off = 0;
            do {
                n = size - off;
                flag = 0;
                if (n >= 0x100) {
                    n = 0x100;
                }
                len = (n + 0x7F) & ~0x7F;
                if (func_80050434(fd, off + 0x100, 0) == -1) {
                    break;
                }
                if (func_80050444(fd, buf, len) != len) {
                    break;
                }
                if (off == 0) {
                    size = ((short *)buf)[1] * 2 + 2;
                    ((u16 *)buf)[3] |= 0x400;
                    flag = 1;
                    if (size < n) {
                        n = size;
                    }
                }
                for (j = 0; j < n / 2; j++) {
                    if (off + j * 2 >= size - 2) {
                        ((u16 *)buf)[j] = sum;
                        flag = 1;
                    } else {
                        sum += ((u16 *)buf)[j];
                    }
                }
                if (flag) {
                    len = (n + 0x7F) & ~0x7F;
                    if (func_80050434(fd, off + 0x100, 0) == -1) {
                        break;
                    }
                    if (func_80050454(fd, buf, len) != len) {
                        break;
                    }
                }
                off += n;
            } while (off < size);
            if (off >= size) {
                ret = 0;
            }
        }
    }
    func_80050464(fd);
    return ret;
}
#else
INCLUDE_ASM("asm/nonmatchings/code_8003B900", func_8003C790);
#endif

extern unsigned char D_8006ABC4[];
extern unsigned char D_8006ADC4[][2];
extern u16 D_800B5280[];
short *func_8003EAD8(short);
short func_8003E9E4(short);

static inline unsigned char card_ord2(unsigned char c)
{
    short i;

    for (i = 0; i < 0x5F; i++) {
        if (D_8006AE84[i] == c) {
            return i + 0x20;
        }
    }
    return 0;
}

short func_8003CB48(unsigned char *name, short slot)
{
    u16 buf[0x100];
    short r;
    short i;
    short j;
    short k;
    unsigned char c;
    char *p;
    int fd;
    int fd0;
    u32 size;
    u32 blocks;
    u32 off;
    u32 n;
    u32 idx;
    u16 sum;
    short err;

    if (D_8007F4A8) {
        cardA_wait();
    }
    do {
        r = func_8003BCC4();
    } while (r < 0);
    if (r != 0) {
        return -1;
    }
    p = (char *)func_8003B654(name, 1);
    if (p == 0) {
        return -1;
    }
    size = func_8003EAD8(slot)[1] * 2 + 2;
    blocks = (size + 0x20FF) >> 13;
    fd = func_80050424(p, 2);
    fd0 = fd;
    if (fd == -1) {
        fd = func_80050424(p, (blocks << 16) | 0x200);
        if (fd == fd0) {
            return 1;
        }
        func_80050464(fd);
        fd = func_80050424(p, 2);
        if (fd == fd0) {
            return -1;
        }
    }
    for (i = 0; i < 8; i++) {
        c = card_ord2(name[i]);
        if (c < 0x20) {
            break;
        }
        D_8006ABC4[0x24 + i * 2] = D_8006ADC4[c - 0x20][0];
        D_8006ABC4[0x25 + i * 2] = D_8006ADC4[c - 0x20][1];
    }
    for (; i < 8; i++) {
        D_8006ABC4[0x24 + i * 2] = D_8006ADC4[0][0];
        D_8006ABC4[0x25 + i * 2] = D_8006ADC4[0][1];
    }
    sum = 0;
    err = 1;
    k = func_8003E9E4(slot);
    if (func_80050454(fd, D_8006ABC4, 0x100) == 0x100) {
        for (off = 0; off < size; off += n) {
            n = size - off;
            if (n > 0x200) {
                n = 0x200;
            }
            for (j = 0; j < (int)(n / 2); j++) {
                idx = off + j * 2;
                if (idx != 0) {
                    buf[j] = D_800B5280[k];
                    if (idx == 6) {
                        buf[j] |= 0x400;
                    }
                } else {
                    buf[j] = 0;
                }
                if (off + j * 2 >= size - 2) {
                    buf[j] = sum;
                } else {
                    sum += buf[j];
                }
                k++;
                if (k >= 0x1000) {
                    k = 0;
                }
            }
            n = (n + 0x7F) & ~0x7F;
            if (func_80050454(fd, buf, n) != n) {
                break;
            }
        }
        if (off >= size) {
            err = 0;
        }
    }
    if (func_80050464(fd) == -1) {
        err = 1;
    }
    if (err) {
        return -1;
    }
    return 0;
}

#ifdef NON_MATCHING
/* 4 insns (aligned), a v0/v1 swap: orig has `sll v1,v0,1; addiu v0,v1,2;
 * sll s5,v0,16; addiu v0,v1,1`, here 2*x is in v0 and 2*x+2 in v1.
 * - The bound is `size / 2 - 1`: size is even, so combine drops the sign-bit
 *   add and leaves `(use (n<<16 reg))` at the label. That use makes the reg
 *   cross the call (s5) and gives sra s1,1; a second use-only pseudo gives
 *   the 8 spare frame bytes (no pad[] needed).
 * - `size = n` before the range test puts the sll s5 before the test.
 * - Left: the 2*x pseudo is block-local, so local-alloc ties it to the lh and
 *   to 2*x+1 (all v0). Orig gives it v1, which happens when it is live in two
 *   basic blocks. Orig had a second conditional between `size = n` and the
 *   range test whose body was a dead store: flow deletes the store, the
 *   branch still splits the block for local-alloc, and jump2 then deletes it
 *   without a trace. `if (size <= 0) { len = 0; }` there is a full MATCH (0);
 *   any condition on n or size works, and any variable that is used elsewhere
 *   but overwritten before its next read (len, p, sum). Not promoted: that is
 *   a dead statement and the target does not show what the original said.
 *   Forms where the store is live, and parity tests that combine folds, fail.
 * - `for (i = sum = 0; ...)` gives the orig loop (first test against r, known
 *   0, in s4; i copied from sum). The inline helper reproduces the unfolded
 *   (slot<<4)+D_800B5190+8 address. */
extern short D_800B3190[];
int func_80050434();

static inline Unk800B5190 *card_entry(short i)
{
    return &D_800B5190[i];
}

short func_8003CF88(short slot)
{
    short r;
    short n;
    int size;
    short i;
    short sum;
    short err;
    int len;
    int p;
    int fd;

    if (D_8007F4A8) {
        do {
            if (func_80050404(D_8007F4AC) == 1) {
                if (!D_8007F4CC) {
                    r = 0;
                    continue;
                }
            } else if (func_80050404(D_8007F4B0) == 1) {
                r = 1;
                continue;
            } else if (func_80050404(D_8007F4B4) == 1) {
                r = 2;
                continue;
            } else if (func_80050404(D_8007F4B8) != 1) {
                r = -1;
                continue;
            }
            D_8007F4CC = 0;
            r = 3;
        } while (r < 0);
    }
    do {
        r = func_8003BCC4();
    } while (r < 0);
    if (r == 1) {
        return 1;
    }
    if (r == 4) {
        return 2;
    }
    if (r != 0) {
        return -1;
    }
    if (slot >= D_8007F4A6 || !(p = func_8003B654(card_entry(slot)->unk8, D_800B3170[slot]))) {
        return -1;
    }
    fd = func_80050424(p, 1);
    err = -1;
    if (fd == -1) {
        return 3;
    }
    if (func_80050434(fd, 0x100, 0) != -1 && func_80050444(fd, D_800B3190, 0x80) == 0x80) {
        n = D_800B3190[1] * 2 + 2;
        size = n;
        if (n > 0 && n <= 0x2000) {
            if (size > 0x80) {
                len = (size - 1) & 0xFFFF80;
                if (func_80050444(fd, &D_800B3190[0x40], len) != len) {
                    goto close;
                }
            }
            for (i = sum = 0; i < size / 2 - 1; i++) {
                sum += D_800B3190[i];
            }
            err = (D_800B3190[i] != sum) ? 4 : 0;
        }
    }
close:
    if (func_80050464(fd) == -1) {
        err = -1;
    }
    return err ? 4 : 0;
}
#else
INCLUDE_ASM("asm/nonmatchings/code_8003B900", func_8003CF88);
#endif

short func_8003D238(void)
{
    SaveData save;
    short r;
    short i;
    int sum;
    int *w;
    int fd;
    int fd0;
    short err;

    do {
        r = func_8003BCC4();
    } while (r < 0);
    if (r != 0) {
        return -1;
    }
    for (i = 0; i < 0x40; i++) {
        save.stage[i].unk0[0] = D_800696D8[i].unk14[0];
        save.stage[i].unk0[1] = D_800696D8[i].unk14[1];
        save.stage[i].unk0[2] = D_800696D8[i].unk14[2];
        save.stage[i].unk0[3] = D_800696D8[i].unk14[3];
        save.stage[i].unk4 = D_800696D8[i].unk18;
        save.stage[i].unk8 = D_800696D8[i].unk1C;
        save.stage[i].unkC = 0;
        save.stage[i].unkE = 0;
        save.stage[i].unk10 = 0;
    }
    for (i = 0; i < 5; i++) {
        save.rec[i] = D_800B3130[i];
    }
    for (i = 0; i < 4; i++) {
        save.unk53C[i] = 0;
    }
    w = (int *)&save;
    sum = 0;
    for (i = 0; i < 0x153; i++) {
        sum += w[i];
    }
    save.sum = sum;
    D_8006ACC4[3] = 1;
    fd = func_80050424(D_8001087C, 2);
    fd0 = fd;
    if (fd == -1) {
        fd = func_80050424(D_8001087C, 0x10200);
        if (fd == fd0) {
            return 1;
        }
        func_80050464(fd);
        fd = func_80050424(D_8001087C, 2);
        if (fd == fd0) {
            return -1;
        }
    }
    err = 1;
    if (func_80050454(fd, D_8006ACC4, 0x100) == 0x100) {
        if (func_80050454(fd, &save, 0x580) != 0x580) {
            err = 1;
        } else {
            err = 0;
        }
    }
    if (func_80050464(fd) == -1) {
        err = 1;
    }
    if (err) {
        return -1;
    }
    return 0;
}

short func_8003D4D8(void)
{
    SaveData save;
    unsigned char hdr[0x100];
    short r;
    int fd;
    short err;
    short i;
    int sum;
    int *w;

    do {
        r = func_8003BCC4();
    } while (r < 0);
    if (r == 1) {
        return 1;
    }
    if (r == 4) {
        return 2;
    }
    if (r != 0) {
        return -1;
    }
    fd = func_80050424(D_8001087C, 1);
    if (fd == -1) {
        return 3;
    }
    err = 4;
    if (func_80050444(fd, hdr, 0x100) == 0x100 && hdr[3] == 1) {
        if (func_80050444(fd, &save, 0x580) != 0x580) {
            err = 4;
        } else {
            err = 0;
        }
    }
    if (func_80050464(fd) == -1) {
        err = 4;
    }
    if (err) {
        return err;
    }
    w = (int *)&save;
    sum = 0;
    for (i = 0; i < 0x153; i++) {
        sum += w[i];
    }
    if (save.sum != sum) {
        return 4;
    }
    for (i = 0; i < 0x40; i++) {
        D_800696D8[i].unk14[0] = save.stage[i].unk0[0];
        D_800696D8[i].unk14[1] = save.stage[i].unk0[1];
        D_800696D8[i].unk14[2] = save.stage[i].unk0[2];
        D_800696D8[i].unk14[3] = save.stage[i].unk0[3];
        D_800696D8[i].unk18 = save.stage[i].unk4;
        D_800696D8[i].unk1C = save.stage[i].unk8;
    }
    for (i = 0; i < 5; i++) {
        D_800B3130[i] = save.rec[i];
    }
    return 0;
}

short func_8003D720(void)
{
    return D_8007F4A6;
}

Unk800B5190 *func_8003D72C(short i)
{
    if (i < 0 || i >= D_8007F4A6) {
        return 0;
    }
    return &D_800B5190[i];
}

short func_8003D768(void)
{
    D_8007F4A8 = 0;
    do {
        D_8007F4A2 = func_8003C124();
    } while (D_8007F4A2 < 0);
    return D_8007F4A2;
}

short func_8003D7A0(void)
{
    if (!D_8007F4A2) {
        return 15 - D_8007F4A4;
    }
    return -1;
}

int func_8003D7D0(short i)
{
    int r;

    if (i < D_8007F4A6) {
        r = func_8003B654(D_800B5190[i].unk8, D_800B3170[i]);
        if (r) {
            return func_80050494(r) != 1;
        }
    }
    return 1;
}

short func_8003D844(void)
{
    if (func_80050404(D_8007F4AC) == 1) {
        if (!D_8007F4CC) {
            return 0;
        }
    } else if (func_80050404(D_8007F4B0) == 1) {
        return 1;
    } else if (func_80050404(D_8007F4B4) == 1) {
        return 2;
    } else if (func_80050404(D_8007F4B8) != 1) {
        return -1;
    }
    D_8007F4CC = 0;
    return 3;
}

short func_8003D8D0(void)
{
    short r;

    do {
        if (func_80050404(D_8007F4AC) == 1) {
            if (!D_8007F4CC) {
                r = 0;
                continue;
            }
        } else if (func_80050404(D_8007F4B0) == 1) {
            r = 1;
            continue;
        } else if (func_80050404(D_8007F4B4) == 1) {
            r = 2;
            continue;
        } else if (func_80050404(D_8007F4B8) != 1) {
            r = -1;
            continue;
        }
        D_8007F4CC = 0;
        r = 3;
    } while (r < 0);
    return r;
}

void func_8003D970(void)
{
    func_80050404(D_8007F4AC);
    func_80050404(D_8007F4B0);
    func_80050404(D_8007F4B4);
    func_80050404(D_8007F4B8);
}

int func_8003D9B8(void)
{
    for (;;) {
        if (func_80050404(D_8007F4BC) == 1) {
            return 0;
        }
        if (func_80050404(D_8007F4C0) == 1) {
            return 1;
        }
        if (func_80050404(D_8007F4C4) == 1) {
            return 2;
        }
        if (func_80050404(D_8007F4C8) == 1) {
            return 3;
        }
    }
}

void func_8003DA28(void)
{
    func_80050404(D_8007F4BC);
    func_80050404(D_8007F4C0);
    func_80050404(D_8007F4C4);
    func_80050404(D_8007F4C8);
}

unsigned char func_8003DA70(unsigned char c)
{
    short i;

    for (i = 0; i < 0x5F; i++) {
        if (D_8006AE84[i] == c) {
            return i + 0x20;
        }
    }
    return 0;
}

unsigned char func_8003DAC8(unsigned char c)
{
    if ((unsigned char)(c - 0x20) >= 0x5F) {
        return 0;
    }
    return D_8006AE84[c - 0x20];
}

void func_8003DB00(void)
{
    short r;

    if (D_8007F4A8) {
        do {
            if (func_80050404(D_8007F4AC) == 1) {
                if (!D_8007F4CC) {
                    r = 0;
                    continue;
                }
            } else if (func_80050404(D_8007F4B0) == 1) {
                r = 1;
                continue;
            } else if (func_80050404(D_8007F4B4) == 1) {
                r = 2;
                continue;
            } else if (func_80050404(D_8007F4B8) != 1) {
                r = -1;
                continue;
            }
            D_8007F4CC = 0;
            r = 3;
        } while (r < 0);
    }
}

extern u16 D_800B5280[]; /* 0x1000-entry ring buffer */
extern short D_8007F368;
extern u16 D_8007F330;
u16 D_8007F4D8;

/* ring-buffer element with index wrapped into 0..0xFFF; a statement
 * expression gives each use its own short temp (an inline function or a
 * function-wide temp allocate differently) */
#define RB(e) (*({                                  \
    short t = (e);                                  \
    while ((u16)t >= 0x1000) {                      \
        if (t >= 0) {                               \
            t = t % 0x1000;                         \
        } else {                                    \
            t += 0x1000;                            \
        }                                           \
    }                                               \
    &D_800B5280[t];                                 \
}))

short func_8003DBA4(void)
{
    u16 idx = D_8007F4D8;
    u16 old;

    for (;;) {
        if (D_800B5280[idx] == 0xFFFF) {
            if (RB(idx + 3) & 0x8000) {
                return idx;
            }
            old = idx;
            if ((idx += RB(idx + 1)) >= 0x1000) {
                idx -= 0x1000;
            }
            RB(old) = idx;
            RB(idx) = 0xFFFF;
            RB(idx + 1) = 6;
            RB(idx + 2) = D_8007F368;
            RB(idx + 3) = D_8007F330 & 1;
            return idx;
        }
        idx = RB(idx);
    }
}
