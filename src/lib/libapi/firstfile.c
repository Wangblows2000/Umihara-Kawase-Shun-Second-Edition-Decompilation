#include "lib.h"

/* libapi firstfile: installs a hook in the BIOS device table entry of the
   device named by the path prefix, then calls the BIOS firstfile2 */

typedef struct {
    char *name;
    int unk4[12];
    int (*firstfile)();
    int unk38[6];
} DCB; /* BIOS device control block, 0x50 bytes */

#define DCB_TABLE (*(DCB **)0x150)
#define DCB_SIZE (*(u_long *)0x154)

extern int (*_saved_firstfile)();        /* saved device firstfile */
extern char _firstfile_dev[];          /* device name */
extern int strcmp(char *s1, char *s2); /* strcmp */
extern void *firstfile2(char *name, void *dir); /* firstfile2 (BIOS) */
int _firstfile_hook(int *a, int b, int c);

/* firstfile */
void *firstfile(char *name, void *dir)
{
    char *s;
    char *d;
    DCB *p;
    DCB *tbl;
    u_long n;
    int found;

    s = name;
    d = _firstfile_dev;
    while (*s > ':')
        *d++ = *s++;
    *d = 0;

    tbl = DCB_TABLE;
    n = DCB_SIZE / sizeof(DCB);
    for (p = tbl; p < tbl + n; p++) {
        if (p->name != 0 && strcmp(p->name, _firstfile_dev) == 0) {
            _saved_firstfile = p->firstfile;
            found = 1;
            goto done;
        }
    }
    found = 0;
done:
    if (!found)
        return 0;

    tbl = DCB_TABLE;
    n = DCB_SIZE / sizeof(DCB);
    for (p = tbl; p < tbl + n; p++) {
        if (p->name != 0 && strcmp(p->name, _firstfile_dev) == 0) {
            p->firstfile = _firstfile_hook;
            break;
        }
    }
    return firstfile2(name, dir);
}

/* _firstfile_hook */
int _firstfile_hook(int *a, int b, int c)
{
    DCB *p;
    DCB *tbl;
    u_long n;
    int (*f)();

    if (*a == 0)
        *a = 1;
    tbl = DCB_TABLE;
    n = DCB_SIZE / sizeof(DCB);
    f = _saved_firstfile;
    for (p = tbl; p < tbl + n; p++) {
        if (p->name != 0 && strcmp(p->name, _firstfile_dev) == 0) {
            p->firstfile = f;
            break;
        }
    }
    return _saved_firstfile(a, b, c);
}
