#include "lib.h"

/* libapi firstfile: installs a hook in the BIOS device table entry of the
   device named by the path prefix, then calls the BIOS _firstfile */

typedef struct {
    char *name;
    int unk4[12];
    int (*firstfile)();
    int unk38[6];
} DCB; /* BIOS device control block, 0x50 bytes */

#define DCB_TABLE (*(DCB **)0x150)
#define DCB_SIZE (*(u_long *)0x154)

extern int (*D_800B7648)();        /* saved device firstfile */
extern char D_800B7650[];          /* device name */
extern int func_800507C4(char *s1, char *s2); /* strcmp */
extern void *func_80050744(char *name, void *dir); /* _firstfile (BIOS) */
int func_80050640(int *a, int b, int c);

/* firstfile */
void *func_800504A4(char *name, void *dir)
{
    char *s;
    char *d;
    DCB *p;
    DCB *tbl;
    u_long n;
    int found;

    s = name;
    d = D_800B7650;
    while (*s > ':')
        *d++ = *s++;
    *d = 0;

    tbl = DCB_TABLE;
    n = DCB_SIZE / sizeof(DCB);
    for (p = tbl; p < tbl + n; p++) {
        if (p->name != 0 && func_800507C4(p->name, D_800B7650) == 0) {
            D_800B7648 = p->firstfile;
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
        if (p->name != 0 && func_800507C4(p->name, D_800B7650) == 0) {
            p->firstfile = func_80050640;
            break;
        }
    }
    return func_80050744(name, dir);
}

/* _firstfile_hook */
int func_80050640(int *a, int b, int c)
{
    DCB *p;
    DCB *tbl;
    u_long n;
    int (*f)();

    if (*a == 0)
        *a = 1;
    tbl = DCB_TABLE;
    n = DCB_SIZE / sizeof(DCB);
    f = D_800B7648;
    for (p = tbl; p < tbl + n; p++) {
        if (p->name != 0 && func_800507C4(p->name, D_800B7650) == 0) {
            p->firstfile = f;
            break;
        }
    }
    return D_800B7648(a, b, c);
}
