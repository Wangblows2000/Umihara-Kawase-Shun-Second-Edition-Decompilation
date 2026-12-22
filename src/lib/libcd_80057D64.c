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

extern int printf(char *fmt, ...);             /* printf */
extern char *strcpy(char *dst, const char *src);      /* inlined: builtins on */
extern char *strcpy(char *dst, const char *src);      /* builtin */
extern int strcmp(char *s1, char *s2);         /* strcmp */
extern int strncmp(char *s1, char *s2, int n);  /* strncmp */
extern char *memcpy(char *d, char *s, int n);  /* memcpy */
extern int CdControl(u_char com, u_char *param, u_char *result); /* CdControl */
extern CdlLOC *CdIntToPos(int i, CdlLOC *p);       /* CdIntToPos */
extern int CdRead(int sectors, u_long *buf, int mode); /* CdRead */
extern int CdReadSync(int mode, u_char *result);   /* CdReadSync */

int func_8005803C(char *s1, char *s2);
int CD_newmedia(void);
int func_80058320(int dir, char *name);
int CD_cachefile(int dir);
int cd_read(int sectors, int lba, u_long *buf);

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

/* CdSearchFile */
CdlFILE *CdSearchFile(CdlFILE *fp, char *name)
{
    char tmp[32];
    char *p, *q;
    int i, dir;

    if (D_8007D4EC != D_8007D1D4) {
        if (!CD_newmedia())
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
            printf(D_800111DC, name, i);
        return 0;
    }
    if (tmp[0] == 0) {
        if (D_8007D1C8 > 0)
            printf(D_800111F8, name);
        return 0;
    }
    *q = 0;
    if (CD_cachefile(dir) == 0) {
        if (D_8007D1C8 > 0)
            printf(D_80011210);
        return 0;
    }
    if (D_8007D1C8 > 1)
        printf(D_8001122C, tmp);
    for (i = 0; i < 64; i++) {
        if (D_800B9378[i].name[0] == 0)
            break;
        if (func_8005803C(D_800B9378[i].name, tmp)) {
            if (D_8007D1C8 > 1)
                printf(D_8001124C, tmp);
            *fp = D_800B9378[i];
            return &D_800B9378[i];
        }
    }
    if (D_8007D1C8 > 0)
        printf(D_80011258, tmp);
    return 0;
}

/* _cmp */
int func_8005803C(char *s1, char *s2)
{
    return strncmp(s1, s2, 12) == 0;
}

/* CD_newmedia */
int CD_newmedia(void)
{
    u_char *buf = D_800BAF78;
    u_char *cp;
    int i, n;
    int ptbl;

    if ((n = cd_read(1, 16, (u_long *)buf)) != 1) {
        if (D_8007D1C8 > 0)
            printf(D_80011268);
        return 0;
    }
    if (strncmp((char *)buf + 1, D_80011294, 5)) {
        if (D_8007D1C8 > 0)
            printf(D_8001129C);
        return 0;
    }
    *(B4 *)&ptbl = *(B4 *)&buf[0x8C];
    if (cd_read(1, ptbl, (u_long *)buf) != n) {
        if (D_8007D1C8 > 0)
            printf(D_800112CC, ptbl);
        return 0;
    }
    if (D_8007D1C8 > 1)
        printf(D_800112F0);
    cp = buf;
    i = 0;
    while (cp < buf + 2048) {
        if (*cp == 0)
            break;
        *(B4 *)&D_800B9978[i].pos = *(B4 *)(cp + 2);
        D_800B9978[i].parent = cp[6];
        D_800B9978[i].id = i + 1;
        memcpy(D_800B9978[i].name, (char *)cp + 8, cp[0]);
        D_800B9978[i].name[cp[0]] = 0;
        cp += cp[0] + 8 + (cp[0] & 1);
        if (D_8007D1C8 > 1)
            printf(D_80011310, D_800B9978[i].pos, D_800B9978[i].id,
                          D_800B9978[i].parent, D_800B9978[i].name);
        if (++i >= 128)
            break;
    }
    if (i < 128)
        D_800B9978[i].parent = 0;
    D_8007D4E8 = 0;
    if (D_8007D1C8 > 1)
        printf(D_80011324, i);
    return 1;
}

/* CD_searchdir */
int func_80058320(int dir, char *name)
{
    int i;

    for (i = 0; i < 128; i++) {
        if (D_800B9978[i].parent == 0)
            break;
        if (D_800B9978[i].parent == dir && strcmp(name, D_800B9978[i].name) == 0)
            return i + 1;
    }
    return -1;
}

/* CD_cachefile */
int CD_cachefile(int dir)
{
    u_char *cp;
    int i;
    int pos;

    if (dir == D_8007D4E8)
        return 1;
    if (cd_read(1, (D_800B9978 + dir - 1)->pos, (u_long *)D_800BAF78) != 1) {
        if (D_8007D1C8 > 0)
            printf("CD_cachefile: dir not found\n");
        return -1;
    }
    if (D_8007D1C8 > 1)
        printf("CD_cachefile: searching...\n");
    cp = D_800BAF78;
    i = 0;
    while (cp < D_800BAF78 + 2048) {
        if (*cp == 0)
            break;
        *(B4 *)&pos = *(B4 *)(cp + 2);
        CdIntToPos(pos, &D_800B9378[i].pos);
        *(B4 *)&D_800B9378[i].size = *(B4 *)(cp + 10);
        switch (i) {
        case 0:
            strcpy(D_800B9378[0].name, ".");
            break;
        case 1:
            strcpy(D_800B9378[1].name, "..");
            break;
        default:
            memcpy(D_800B9378[i].name, (char *)cp + 33, cp[32]);
            D_800B9378[i].name[cp[32]] = 0;
            break;
        }
        if (D_8007D1C8 > 1)
            printf("\t(%02x:%02x:%02x) %8d %s\n", D_800B9378[i].pos.minute, D_800B9378[i].pos.second,
                          D_800B9378[i].pos.sector, D_800B9378[i].size, D_800B9378[i].name);
        cp += cp[0];
        if (++i >= 64)
            break;
    }
    D_8007D4E8 = dir;
    if (i < 64)
        D_800B9378[i].name[0] = 0;
    if (D_8007D1C8 > 1)
        printf("CD_cachefile: %d files found\n", i);
    return 1;
}

/* cd_read */
int cd_read(int sectors, int lba, u_long *buf)
{
    CdlLOC p;

    CdIntToPos(lba, &p);
    CdControl(2, (u_char *)&p, 0);
    CdRead(sectors, buf, 0x80);
    return CdReadSync(0, 0) == 0;
}
