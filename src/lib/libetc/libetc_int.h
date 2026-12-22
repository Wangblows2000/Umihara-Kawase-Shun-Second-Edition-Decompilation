#ifndef LIBETC_INT_H
#define LIBETC_INT_H

/* Private declarations of libetc: interrupt handling and vertical blank. */

#include "psyq/types.h"

/* functions behind the public callback functions, 0x1C bytes. The DMA and the
   vertical blank handler are filled in by startIntr. */
typedef struct {
    char *rcsid;                    /* 0x00 */
    void *(*dma_callback)();        /* 0x04 setIntrDMA */
    void *(*interrupt_callback)();  /* 0x08 setIntr */
    void *(*reset_callback)();      /* 0x0C startIntr */
    void *(*stop_callback)();       /* 0x10 stopIntr */
    void *(*vsync_callback)();      /* 0x14 setIntrVSync */
    void *(*restart_callback)();    /* 0x18 restartIntr */
} INTR_IFACE;

/* state of the interrupt handling, 0x1068 bytes */
typedef struct {
    u_short initialized;    /* 0x00 */
    u_short in_callback;    /* 0x02 CheckCallback */
    void (*handlers[11])(); /* 0x04 InterruptCallback */
    u_short enabled;        /* 0x30 interrupts with a handler */
    u_short saved_mask;     /* 0x32 I_MASK and DPCR while stopped */
    int saved_pcr;          /* 0x34 */
    int buf[12];            /* 0x38 jmp_buf of the exception exit ... */
    int stack[1024];        /* 0x68 ... and the stack used after it */
} INTR_ENV;

extern INTR_IFACE *intr_jtb;
extern INTR_ENV intrEnv;

void *startIntrVSync(void); /* intr_vb.c */
void *startIntrDMA(void);   /* intr_dma.c */

/* Vcount, the number of vertical blanks, is declared by the files: vsync.c
   needs it volatile, intr_vb.c not */

#endif /* LIBETC_INT_H */
