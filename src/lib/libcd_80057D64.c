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

extern CdlFILE CD_file[64]; /* file cache of the current directory */
extern CD_DIR CD_dir[128]; /* directories */
extern u_char CD_sector_buf[2048]; /* sector buffer */
extern int CD_cached_dir; /* cached directory */
extern int CD_media_nopen; /* media change count at the last CD_newmedia */
extern int CD_nopen; /* media change (shell open) count */
extern int CD_debug; /* CD_debug */

extern char str_path_level_error[]; /* "%s: path level (%d) error\n" */
extern char str_dir_not_found[]; /* "%s: dir was not found\n" */
extern char str_disc_error[]; /* "CdSearchFile: disc error\n" */
extern char str_searching[]; /* "CdSearchFile: searching %s...\n" */
extern char str_file_found[]; /* "%s:  found\n" */
extern char str_file_not_found[]; /* "%s: not found\n" */
extern char str_newmedia_PVD_error[]; /* "CD_newmedia: Read error in cd_read(PVD)\n" */
extern char str_CD001[]; /* "CD001" */
extern char str_newmedia_format_error[]; /* "CD_newmedia: Disc format error in cd_read(PVD)\n" */
extern char str_newmedia_PT_error[]; /* "CD_newmedia: Read error (PT:%08x)\n" */
extern char str_newmedia_searching[]; /* "CD_newmedia: sarching dir..\n" */
extern char str_newmedia_dir[]; /* "\t%08x,%04x,%04x,%s\n" */
extern char str_newmedia_found[]; /* "CD_newmedia: %d dir entries found\n" */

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

int _cmp(char *s1, char *s2);
int CD_newmedia(void);
int CD_searchdir(int dir, char *name);
int CD_cachefile(int dir);
int cd_read(int sectors, int lba, u_long *buf);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", str_path_level_error);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", str_dir_not_found);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", str_disc_error);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", str_searching);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", str_file_found);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", str_file_not_found);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", str_newmedia_PVD_error);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", str_CD001);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", str_newmedia_format_error);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", str_newmedia_PT_error);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", str_newmedia_searching);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", str_newmedia_dir);

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80057D64", str_newmedia_found);

/* CdSearchFile */
CdlFILE *CdSearchFile(CdlFILE *fp, char *name)
{
    char tmp[32];
    char *p, *q;
    int i, dir;

    if (CD_media_nopen != CD_nopen) {
        if (!CD_newmedia())
            return 0;
        CD_media_nopen = CD_nopen;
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
        if ((dir = CD_searchdir(dir, tmp)) == -1) {
            tmp[0] = 0;
            break;
        }
    }
    if (i >= 8) {
        if (CD_debug > 0)
            printf(str_path_level_error, name, i);
        return 0;
    }
    if (tmp[0] == 0) {
        if (CD_debug > 0)
            printf(str_dir_not_found, name);
        return 0;
    }
    *q = 0;
    if (CD_cachefile(dir) == 0) {
        if (CD_debug > 0)
            printf(str_disc_error);
        return 0;
    }
    if (CD_debug > 1)
        printf(str_searching, tmp);
    for (i = 0; i < 64; i++) {
        if (CD_file[i].name[0] == 0)
            break;
        if (_cmp(CD_file[i].name, tmp)) {
            if (CD_debug > 1)
                printf(str_file_found, tmp);
            *fp = CD_file[i];
            return &CD_file[i];
        }
    }
    if (CD_debug > 0)
        printf(str_file_not_found, tmp);
    return 0;
}

/* _cmp */
int _cmp(char *s1, char *s2)
{
    return strncmp(s1, s2, 12) == 0;
}

/* CD_newmedia */
int CD_newmedia(void)
{
    u_char *buf = CD_sector_buf;
    u_char *cp;
    int i, n;
    int ptbl;

    if ((n = cd_read(1, 16, (u_long *)buf)) != 1) {
        if (CD_debug > 0)
            printf(str_newmedia_PVD_error);
        return 0;
    }
    if (strncmp((char *)buf + 1, str_CD001, 5)) {
        if (CD_debug > 0)
            printf(str_newmedia_format_error);
        return 0;
    }
    *(B4 *)&ptbl = *(B4 *)&buf[0x8C];
    if (cd_read(1, ptbl, (u_long *)buf) != n) {
        if (CD_debug > 0)
            printf(str_newmedia_PT_error, ptbl);
        return 0;
    }
    if (CD_debug > 1)
        printf(str_newmedia_searching);
    cp = buf;
    i = 0;
    while (cp < buf + 2048) {
        if (*cp == 0)
            break;
        *(B4 *)&CD_dir[i].pos = *(B4 *)(cp + 2);
        CD_dir[i].parent = cp[6];
        CD_dir[i].id = i + 1;
        memcpy(CD_dir[i].name, (char *)cp + 8, cp[0]);
        CD_dir[i].name[cp[0]] = 0;
        cp += cp[0] + 8 + (cp[0] & 1);
        if (CD_debug > 1)
            printf(str_newmedia_dir, CD_dir[i].pos, CD_dir[i].id,
                          CD_dir[i].parent, CD_dir[i].name);
        if (++i >= 128)
            break;
    }
    if (i < 128)
        CD_dir[i].parent = 0;
    CD_cached_dir = 0;
    if (CD_debug > 1)
        printf(str_newmedia_found, i);
    return 1;
}

/* CD_searchdir */
int CD_searchdir(int dir, char *name)
{
    int i;

    for (i = 0; i < 128; i++) {
        if (CD_dir[i].parent == 0)
            break;
        if (CD_dir[i].parent == dir && strcmp(name, CD_dir[i].name) == 0)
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

    if (dir == CD_cached_dir)
        return 1;
    if (cd_read(1, (CD_dir + dir - 1)->pos, (u_long *)CD_sector_buf) != 1) {
        if (CD_debug > 0)
            printf("CD_cachefile: dir not found\n");
        return -1;
    }
    if (CD_debug > 1)
        printf("CD_cachefile: searching...\n");
    cp = CD_sector_buf;
    i = 0;
    while (cp < CD_sector_buf + 2048) {
        if (*cp == 0)
            break;
        *(B4 *)&pos = *(B4 *)(cp + 2);
        CdIntToPos(pos, &CD_file[i].pos);
        *(B4 *)&CD_file[i].size = *(B4 *)(cp + 10);
        switch (i) {
        case 0:
            strcpy(CD_file[0].name, ".");
            break;
        case 1:
            strcpy(CD_file[1].name, "..");
            break;
        default:
            memcpy(CD_file[i].name, (char *)cp + 33, cp[32]);
            CD_file[i].name[cp[32]] = 0;
            break;
        }
        if (CD_debug > 1)
            printf("\t(%02x:%02x:%02x) %8d %s\n", CD_file[i].pos.minute, CD_file[i].pos.second,
                          CD_file[i].pos.sector, CD_file[i].size, CD_file[i].name);
        cp += cp[0];
        if (++i >= 64)
            break;
    }
    CD_cached_dir = dir;
    if (i < 64)
        CD_file[i].name[0] = 0;
    if (CD_debug > 1)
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
