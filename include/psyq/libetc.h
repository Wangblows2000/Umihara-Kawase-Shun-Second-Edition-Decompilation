#ifndef PSYQ_LIBETC_H
#define PSYQ_LIBETC_H

/* libetc: interrupt callbacks, vertical blank, video mode, simple pad reading. */

#include "psyq/types.h"

/* video modes */
#define MODE_NTSC 0
#define MODE_PAL 1

/* bits of PadRead; the second pad is in the upper halfword */
#define PADLup (1 << 12)
#define PADLright (1 << 13)
#define PADLdown (1 << 14)
#define PADLleft (1 << 15)
#define PADRup (1 << 4)    /* triangle */
#define PADRright (1 << 5) /* circle */
#define PADRdown (1 << 6)  /* cross */
#define PADRleft (1 << 7)  /* square */
#define PADL2 (1 << 0)
#define PADR2 (1 << 1)
#define PADL1 (1 << 2)
#define PADR1 (1 << 3)
#define PADselect (1 << 8)
#define PADstart (1 << 11)

/* interrupts and callbacks; the old function is returned */
int ResetCallback(void);
int StopCallback(void);
int RestartCallback(void);
int CheckCallback(void);
void *InterruptCallback(int irq, void (*func)());
void *DMACallback(int dma, void (*func)());
void *VSyncCallback(void (*func)());
void *VSyncCallbacks(int ch, void (*func)());
int GetIntrMask(void);
int SetIntrMask(int mask);

/* mode 0: wait for the next vertical blank, n > 1: until n blanks after the last
   call that waited, 1: do not wait; the result is the time since that call in
   horizontal blanks. -1: only returns the number of vertical blanks */
int VSync(int mode);

int SetVideoMode(int mode);
int GetVideoMode(void);

void PadInit(int mode);
u_long PadRead(int id);
void PadStop(void);

#endif /* PSYQ_LIBETC_H */
