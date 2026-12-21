#include "lib.h"

/* libcd iso9660.c (CdSearchFile) */

typedef struct {
    u_char minute;
    u_char second;
    u_char sector;
    u_char track;
} CdlLOC;

typedef struct {
    CdlLOC pos;    /* 0x00 */
    u_long size;   /* 0x04 */
    char name[16]; /* 0x08 */
} CdlFILE;

/* directory (path table) entry */
typedef struct {
    int id;        /* 0x00 */
    int parent;    /* 0x04 */
    int pos;       /* 0x08 */
    char name[32]; /* 0x0C */
} CD_DIR;

/* 4 bytes copied from an unaligned field of a directory record */
typedef struct {
    char c[4];
} B4;

extern CdlFILE D_800B9378[64]; /* file cache of the current directory */
extern CD_DIR D_800B9978[128]; /* directories */
extern u_char D_800BAF78[2048]; /* sector buffer */
extern int D_8007D4E8; /* cached directory */
extern int D_8007D4EC; /* media change count at the last CD_newmedia */
extern int D_8007D1D4; /* media change (shell open) count */
extern int D_8007D1C8; /* CD_debug */

extern char D_800111DC[]; /* "%s: path level (%d) error\n" */
extern char D_800111F8[]; /* "%s: dir was not found\n" */
extern char D_80011210[]; /* "CdSearchFile: disc error\n" */
extern char D_8001122C[]; /* "CdSearchFile: searching %s...\n" */
extern char D_8001124C[]; /* "%s:  found\n" */
extern char D_80011258[]; /* "%s: not found\n" */
extern char D_80011268[]; /* "CD_newmedia: Read error in cd_read(PVD)\n" */
extern char D_80011294[]; /* "CD001" */
extern char D_8001129C[]; /* "CD_newmedia: Disc format error in cd_read(PVD)\n" */
extern char D_800112CC[]; /* "CD_newmedia: Read error (PT:%08x)\n" */
extern char D_800112F0[]; /* "CD_newmedia: sarching dir..\n" */
extern char D_80011310[]; /* "\t%08x,%04x,%04x,%s\n" */
extern char D_80011324[]; /* "CD_newmedia: %d dir entries found\n" */
extern char D_80011348[]; /* "CD_cachefile: dir not found\n" */
extern char D_80011368[]; /* "CD_cachefile: searching...\n" */
extern char D_80011384[]; /* "." */
extern char D_80011388[]; /* ".." */
extern char D_8001138A[];
extern char D_8001138C[]; /* "\t(%02x:%02x:%02x) %8d %s\n" */
extern char D_800113A8[]; /* "CD_cachefile: %d files found\n" */

extern int func_80050974(char *fmt, ...);             /* printf */
extern int func_800507C4(char *s1, char *s2);         /* strcmp */
extern int func_80050884(char *s1, char *s2, int n);  /* strncmp */
extern char *func_80055A34(char *d, char *s, int n);  /* memcpy */
extern int func_80056130(u_char com, u_char *param, u_char *result); /* CdControl */
extern CdlLOC *func_8005A074(int i, CdlLOC *p);       /* CdIntToPos */
extern int func_80058DD4(int sectors, u_long *buf, int mode); /* CdRead */
extern int func_80058F70(int mode, u_char *result);   /* CdReadSync */

int func_8005803C(char *s1, char *s2);
int func_8005805C(void);
int func_80058320(int dir, char *name);
int func_800583C4(int dir);
int func_80058660(int sectors, int lba, u_long *buf);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", D_800111DC);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", D_800111F8);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", D_80011210);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", D_8001122C);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", D_8001124C);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", D_80011258);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", D_80011268);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", D_80011294);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", D_8001129C);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", D_800112CC);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", D_800112F0);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", D_80011310);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", D_80011324);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", D_80011348);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", D_80011368);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", D_80011384);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", D_80011388);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", D_8001138A);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", D_8001138C);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", D_800113A8);

/* CdSearchFile */
#ifdef NON_MATCHING
CdlFILE *func_80057D64(CdlFILE *fp, char *name)
{
    char tmp[16];
    char *p, *q;
    int i, dir;

    if (D_8007D4EC != D_8007D1D4) {
        if (!func_8005805C())
            return 0;
        D_8007D4EC = D_8007D1D4;
    }
    if (name[0] != '\\')
        return 0;
    tmp[0] = 0;
    dir = 1;
    p = name;
    for (i = 0; i < 8; i++) {
        q = tmp;
        while (*p != '\\') {
            if (*p == 0)
                break;
            *q++ = *p++;
        }
        if (*p == 0)
            break;
        p++;
        *q = 0;
        if ((dir = func_80058320(dir, tmp)) == -1) {
            tmp[0] = 0;
            break;
        }
    }
    if (i >= 8) {
        if (D_8007D1C8 > 0)
            func_80050974(D_800111DC, name, i);
        return 0;
    }
    if (tmp[0] == 0) {
        if (D_8007D1C8 > 0)
            func_80050974(D_800111F8, name);
        return 0;
    }
    *q = 0;
    if (func_800583C4(dir) == 0) {
        if (D_8007D1C8 > 0)
            func_80050974(D_80011210);
        return 0;
    }
    if (D_8007D1C8 > 1)
        func_80050974(D_8001122C, tmp);
    for (i = 0; i < 64; i++) {
        if (D_800B9378[i].name[0] == 0)
            break;
        if (func_8005803C(D_800B9378[i].name, tmp)) {
            if (D_8007D1C8 > 1)
                func_80050974(D_8001124C, tmp);
            *fp = D_800B9378[i];
            return &D_800B9378[i];
        }
    }
    if (D_8007D1C8 > 0)
        func_80050974(D_80011258, tmp);
    return 0;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libcd_80057D64", func_80057D64);
#endif

/* _cmp */
int func_8005803C(char *s1, char *s2)
{
    return func_80050884(s1, s2, 12) == 0;
}

/* CD_newmedia */
#ifdef NON_MATCHING
int func_8005805C(void)
{
    u_char *buf = D_800BAF78;
    u_char *cp, *end;
    int i, n;
    int ptbl;

    if ((n = func_80058660(1, 16, (u_long *)buf)) != 1) {
        if (D_8007D1C8 > 0)
            func_80050974(D_80011268);
        return 0;
    }
    if (func_80050884((char *)buf + 1, D_80011294, 5)) {
        if (D_8007D1C8 > 0)
            func_80050974(D_8001129C);
        return 0;
    }
    *(B4 *)&ptbl = *(B4 *)&buf[0x8C];
    if (func_80058660(1, ptbl, (u_long *)buf) != n) {
        if (D_8007D1C8 > 0)
            func_80050974(D_800112CC, ptbl);
        return 0;
    }
    if (D_8007D1C8 > 1)
        func_80050974(D_800112F0);
    cp = buf;
    end = buf + 2048;
    i = 0;
    while (cp < end) {
        if (*cp == 0)
            break;
        *(B4 *)&D_800B9978[i].pos = *(B4 *)(cp + 2);
        D_800B9978[i].id = i + 1;
        D_800B9978[i].parent = cp[6];
        func_80055A34(D_800B9978[i].name, (char *)cp + 8, cp[0]);
        D_800B9978[i].name[cp[0]] = 0;
        cp += cp[0] + 8 + (cp[0] & 1);
        if (D_8007D1C8 > 1)
            func_80050974(D_80011310, D_800B9978[i].pos, D_800B9978[i].id,
                          D_800B9978[i].parent, D_800B9978[i].name);
        if (++i >= 128)
            break;
    }
    if (i < 128)
        D_800B9978[i].parent = 0;
    D_8007D4E8 = 0;
    if (D_8007D1C8 > 1)
        func_80050974(D_80011324, i);
    return 1;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libcd_80057D64", func_8005805C);
#endif

/* CD_searchdir */
int func_80058320(int dir, char *name)
{
    int i;

    for (i = 0; i < 128; i++) {
        if (D_800B9978[i].parent == 0)
            break;
        if (D_800B9978[i].parent == dir && func_800507C4(name, D_800B9978[i].name) == 0)
            return i + 1;
    }
    return -1;
}

/* CD_cachefile */
#ifdef NON_MATCHING
int func_800583C4(int dir)
{
    u_char *cp;
    int i;
    int pos;

    if (dir == D_8007D4E8)
        return 1;
    if (func_80058660(1, D_800B9978[dir - 1].pos, (u_long *)D_800BAF78) != 1) {
        if (D_8007D1C8 > 0)
            func_80050974(D_80011348);
        return -1;
    }
    if (D_8007D1C8 > 1)
        func_80050974(D_80011368);
    cp = D_800BAF78;
    for (i = 0; cp < D_800BAF78 + 2048 && i < 64; i++) {
        if (*cp == 0)
            break;
        *(B4 *)&pos = *(B4 *)(cp + 2);
        func_8005A074(pos, &D_800B9378[i].pos);
        *(B4 *)&D_800B9378[i].size = *(B4 *)(cp + 10);
        switch (i) {
        case 0:
            *(u_short *)D_800B9378[0].name = *(u_short *)D_80011384;
            break;
        case 1:
            *(short *)D_800B9378[1].name = *(short *)D_80011388;
            D_800B9378[1].name[2] = D_8001138A[0];
            break;
        default:
            func_80055A34(D_800B9378[i].name, (char *)cp + 33, cp[32]);
            D_800B9378[i].name[cp[32]] = 0;
            break;
        }
        if (D_8007D1C8 > 1)
            func_80050974(D_8001138C, D_800B9378[i].pos.minute, D_800B9378[i].pos.second,
                          D_800B9378[i].pos.sector, D_800B9378[i].size, D_800B9378[i].name);
        cp += cp[0];
    }
    D_8007D4E8 = dir;
    if (i < 64)
        D_800B9378[i].name[0] = 0;
    if (D_8007D1C8 > 1)
        func_80050974(D_800113A8, i);
    return 1;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libcd_80057D64", func_800583C4);
#endif

/* cd_read */
int func_80058660(int sectors, int lba, u_long *buf)
{
    CdlLOC p;

    func_8005A074(lba, &p);
    func_80056130(2, (u_char *)&p, 0);
    func_80058DD4(sectors, buf, 0x80);
    return func_80058F70(0, 0) == 0;
}
