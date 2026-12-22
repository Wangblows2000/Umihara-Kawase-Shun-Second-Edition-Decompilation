#include "lib.h"

/* libcd: CdInit, cdinit_reset, def_cbsync, def_cbready, def_cbread */

typedef void (*CdlCB)(u_char, u_char *);

extern CdlCB CD_cbsync;    /* CD_cbsync */
extern CdlCB CD_cbready;    /* CD_cbready */
extern void *CD_cbread;    /* CD_cbread */
extern int CD_read_mode;
extern char str_CdInit_failed[];   /* "CdInit: Init failed\n" */

extern int printf(char *fmt, ...);     /* printf */
extern int CD_initvol(void);               /* CD_initintr */
extern int CD_init(void);               /* CD_init */
extern void DeliverEvent(u_long ev, u_long spec); /* DeliverEvent */

int cdinit_reset(void);
void def_cbsync(void);
void def_cbready(void);
void def_cbread(void);

/* CdInit */
int CdInit(void)
{
    int i = 4;

    while (cdinit_reset() != 1) {
        if (--i == -1) {
            printf(str_CdInit_failed);
            return 0;
        }
    }
    CD_cbsync = (CdlCB)def_cbsync;
    CD_cbready = (CdlCB)def_cbready;
    CD_cbread = def_cbread;
    CD_read_mode = 0;
    return 1;
}

/* cdinit_reset */
int cdinit_reset(void)
{
    if (CD_init())
        return 0;
    return CD_initvol() == 0;
}

/* def_cbsync */
void def_cbsync(void)
{
    DeliverEvent(0xF0000003, 0x20);
}

/* def_cbready */
void def_cbready(void)
{
    DeliverEvent(0xF0000003, 0x40);
}

/* def_cbread */
void def_cbread(void)
{
    DeliverEvent(0xF0000003, 0x40);
}

INCLUDE_RODATA("asm/nonmatchings/lib/libcd_80055E24", str_CdInit_failed);
