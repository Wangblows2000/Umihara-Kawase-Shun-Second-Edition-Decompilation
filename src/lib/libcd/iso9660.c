/* libcd iso9660.c: CdSearchFile and its tables of directories and files */

#include "lib.h"
#include "libcd/libcd_int.h"
#include "psyq/memory.h"
#include "psyq/stdio.h"
#include "psyq/strings.h"

/* directory (path table) entry */
typedef struct {
    int id;        /* 0x00 number, from 1 */
    int parent;    /* 0x04 number of the parent, 0 = end of the table */
    int pos;       /* 0x08 first sector */
    char name[32]; /* 0x0C */
} CD_DIR;

/* 4 bytes copied from an unaligned field of a directory record */
typedef struct {
    char c[4];
} B4;

#define MAX_FILE 64 /* files of one directory */
#define MAX_DIR 128
#define MAX_LEVEL 8

extern CdlFILE CD_file[MAX_FILE];  /* files of the last directory */
extern CD_DIR CD_dir[MAX_DIR];     /* directories */
extern u_char CD_sector_buf[2048]; /* sector buffer */
extern int CD_cached_dir;          /* number of the directory in CD_file, 0 = none */
extern int CD_media_nopen;         /* CD_nopen at the last CD_newmedia */

int _cmp(char *s1, char *s2);
int CD_newmedia(void);
int CD_searchdir(int dir, char *name);
int CD_cachefile(int dir);
int cd_read(int sectors, int lba, u_long *buf);

/* Finds the file with the full path name (such as \DIR\NAME.EXT;1) and fills in fp.
   Returns 0 if there is none or the disc cannot be read. */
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
    for (i = 0; i < MAX_LEVEL; i++) {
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
    if (i >= MAX_LEVEL) {
        if (CD_debug > 0)
            printf("%s: path level (%d) error\n", name, i);
        return 0;
    }
    if (tmp[0] == 0) {
        if (CD_debug > 0)
            printf("%s: dir was not found\n", name);
        return 0;
    }
    *q = 0;
    if (CD_cachefile(dir) == 0) {
        if (CD_debug > 0)
            printf("CdSearchFile: disc error\n");
        return 0;
    }
    if (CD_debug > 1)
        printf("CdSearchFile: searching %s...\n", tmp);
    for (i = 0; i < MAX_FILE; i++) {
        if (CD_file[i].name[0] == 0)
            break;
        if (_cmp(CD_file[i].name, tmp)) {
            if (CD_debug > 1)
                printf("%s:  found\n", tmp);
            *fp = CD_file[i];
            return &CD_file[i];
        }
    }
    if (CD_debug > 0)
        printf("%s: not found\n", tmp);
    return 0;
}

/* 1 if the file names are equal; compares only 12 characters */
int _cmp(char *s1, char *s2)
{
    return strncmp(s1, s2, 12) == 0;
}

/* Reads the volume descriptor (sector 16) and the path table into CD_dir.
   Returns 1 or 0. */
int CD_newmedia(void)
{
    u_char *buf = CD_sector_buf;
    u_char *cp;
    int i, n;
    int ptbl;

    if ((n = cd_read(1, 16, (u_long *)buf)) != 1) {
        if (CD_debug > 0)
            printf("CD_newmedia: Read error in cd_read(PVD)\n");
        return 0;
    }
    if (strncmp((char *)buf + 1, "CD001", 5)) {
        if (CD_debug > 0)
            printf("CD_newmedia: Disc format error in cd_read(PVD)\n");
        return 0;
    }
    *(B4 *)&ptbl = *(B4 *)&buf[0x8C]; /* sector of the path table */
    if (cd_read(1, ptbl, (u_long *)buf) != n) {
        if (CD_debug > 0)
            printf("CD_newmedia: Read error (PT:%08x)\n", ptbl);
        return 0;
    }
    if (CD_debug > 1)
        printf("CD_newmedia: sarching dir..\n");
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
            printf("\t%08x,%04x,%04x,%s\n", CD_dir[i].pos, CD_dir[i].id, CD_dir[i].parent, CD_dir[i].name);
        if (++i >= MAX_DIR)
            break;
    }
    if (i < MAX_DIR)
        CD_dir[i].parent = 0;
    CD_cached_dir = 0;
    if (CD_debug > 1)
        printf("CD_newmedia: %d dir entries found\n", i);
    return 1;
}

/* number of the directory name in directory dir, or -1 */
int CD_searchdir(int dir, char *name)
{
    int i;

    for (i = 0; i < MAX_DIR; i++) {
        if (CD_dir[i].parent == 0)
            break;
        if (CD_dir[i].parent == dir && strcmp(name, CD_dir[i].name) == 0)
            return i + 1;
    }
    return -1;
}

/* Reads the files of directory dir (only its first sector) into CD_file.
   Returns 1, or -1 if the sector cannot be read; CdSearchFile tests for 0. */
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
        if (++i >= MAX_FILE)
            break;
    }
    CD_cached_dir = dir;
    if (i < MAX_FILE)
        CD_file[i].name[0] = 0;
    if (CD_debug > 1)
        printf("CD_cachefile: %d files found\n", i);
    return 1;
}

/* reads sectors and waits; 1 = ok */
int cd_read(int sectors, int lba, u_long *buf)
{
    CdlLOC p;

    CdIntToPos(lba, &p);
    CdControl(CdlSetloc, (u_char *)&p, 0);
    CdRead(sectors, buf, CdlModeSpeed);
    return CdReadSync(0, 0) == 0;
}
