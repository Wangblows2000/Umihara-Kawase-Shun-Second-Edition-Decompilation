#include "lib.h"
#include "psyq/libapi.h"
#include "psyq/strings.h"

/* libapi firstfile: installs a hook in the BIOS device table entry of the
   device named by the path prefix, then calls the BIOS firstfile2 */

typedef struct device_table DCB;

/* kernel variables: device table and its size in bytes */
#define DCB_TABLE (*(DCB **)0x150)
#define DCB_SIZE (*(u_long *)0x154)

extern int (*_saved_firstfile)(); /* function of the driver */
extern char _firstfile_dev[];     /* device name */

struct DIRENTRY *firstfile2(char *name, struct DIRENTRY *dir); /* BIOS */
int _firstfile_hook(int *a, int b, int c);

struct DIRENTRY *firstfile(char *name, struct DIRENTRY *dir)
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
        if (p->dt_string != 0 && strcmp(p->dt_string, _firstfile_dev) == 0) {
            _saved_firstfile = p->dt_firstfile;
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
        if (p->dt_string != 0 && strcmp(p->dt_string, _firstfile_dev) == 0) {
            p->dt_firstfile = _firstfile_hook;
            break;
        }
    }
    return firstfile2(name, dir);
}

/* called once instead of the function of the driver, takes itself out again */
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
        if (p->dt_string != 0 && strcmp(p->dt_string, _firstfile_dev) == 0) {
            p->dt_firstfile = f;
            break;
        }
    }
    return _saved_firstfile(a, b, c);
}
