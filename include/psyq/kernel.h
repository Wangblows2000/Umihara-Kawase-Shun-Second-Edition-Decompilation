#ifndef PSYQ_KERNEL_H
#define PSYQ_KERNEL_H

/* Constants and structures of the kernel (BIOS). */

#include "psyq/types.h"

/* event descriptors */
#define DescHW 0xF0000000 /* hardware */
#define DescRC 0xF2000000 /* root counters */
#define DescSW 0xF4000000 /* software */
#define HwCdRom (DescHW | 0x03)
#define HwSPU (DescHW | 0x09)
#define HwCARD (DescHW | 0x11) /* memory card, low level */
#define SwCARD (DescSW | 0x01) /* memory card, file system */
#define RCntCNT0 (DescRC | 0x00) /* pixel clock */
#define RCntCNT1 (DescRC | 0x01) /* horizontal blank */
#define RCntCNT2 (DescRC | 0x02) /* system clock / 8 */
#define RCntCNT3 (DescRC | 0x03) /* vertical blank */

/* event types */
#define EvSpIOE 0x0004     /* end of I/O */
#define EvSpCOMP 0x0020    /* command completed */
#define EvSpDR 0x0040      /* data ready */
#define EvSpTIMOUT 0x0100
#define EvSpNEW 0x2000     /* new card */
#define EvSpERROR 0x8000

/* event modes */
#define EvMdINTR 0x1000   /* call the handler */
#define EvMdNOINTR 0x2000 /* only set the flag for TestEvent */

/* root counter modes (SetRCnt) */
#define RCntMdSP 0x0000     /* count the clock named above */
#define RCntMdSC 0x0001     /* count the system clock */
#define RCntMdGATE 0x0010   /* counters 0 and 1: stop during the blank */
#define RCntMdINTR 0x1000   /* interrupt at the target */
#define RCntMdNOINTR 0x2000

/* open modes; a new file on a memory card: blocks << 16 | FCREAT */
#define FREAD 0x0001
#define FWRITE 0x0002
#define FCREAT 0x0200

/* directory entry of firstfile / nextfile, 0x28 bytes */
struct DIRENTRY {
    char name[20];         /* 0x00 */
    long attr;             /* 0x14 */
    long size;             /* 0x18 in bytes */
    struct DIRENTRY *next; /* 0x1C */
    long head;             /* 0x20 first sector */
    char system[4];        /* 0x24 */
};

/* driver of a device, 0x50 bytes; only the functions used here have names */
struct device_table {
    char *dt_string;        /* 0x00 device name */
    int unk04[12];          /* 0x04 type, block size, description, functions */
    int (*dt_firstfile)();  /* 0x34 */
    int unk38[6];           /* 0x38 more functions */
};

#endif /* PSYQ_KERNEL_H */
