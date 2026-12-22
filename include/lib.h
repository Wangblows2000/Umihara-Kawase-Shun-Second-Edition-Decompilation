#ifndef LIB_H
#define LIB_H

/* Common header for PsyQ library objects (src/lib/). The public headers of the
   libraries are in psyq/, the private ones next to the sources (<lib>_int.h). */

#ifndef DREAMCAST
#include "include_asm.h"
#endif

#include "psyq/types.h"

/* bit of the channel control registers of the DMA (Dn_CHCR): start, and still running */
#define DMA_BUSY 0x01000000

/* interrupts: bits of I_STAT and I_MASK, first argument of InterruptCallback */
#define INT_VBLANK 0
#define INT_CDROM 2
#define INT_DMA 3
#define INT_RCNT0 4
#define INT_RCNT1 5
#define INT_RCNT2 6

/* DMA channels, first argument of DMACallback */
#define DMA_MDEC_IN 0
#define DMA_MDEC_OUT 1
#define DMA_GPU 2
#define DMA_CDROM 3
#define DMA_SPU 4

#ifndef NULL
#define NULL 0
#endif

#endif
