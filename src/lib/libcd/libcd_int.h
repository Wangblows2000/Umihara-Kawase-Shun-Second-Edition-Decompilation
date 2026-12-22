#ifndef LIBCD_INT_H
#define LIBCD_INT_H

/* Private declarations of libcd: state shared by its objects. */

#include "psyq/types.h"
#include "psyq/libcd.h"

/* ---- Drive (bios.c, sys.c, event.c) ---- */

extern CdlCB CD_cbsync;   /* CdSyncCallback */
extern CdlCB CD_cbready;  /* CdReadyCallback */
extern CdlCB CD_cbread;   /* CdReadCallback */
/* values for *D3_CHCR, the start of the transfer from the drive */
#define CD_DMA_START 0x11000000
#define CD_DMA_START_SHARED 0x11400100 /* the CPU gets the bus in between */

extern int CD_read_mode;  /* CdReadMode: 0 or CD_READ_INTR */
#define CD_READ_INTR 1    /* the data transfer of CdRead does not wait, its end is an interrupt */
extern int CD_debug;      /* CdSetDebug: 1 errors, 2 also commands, 3 also drive errors */
extern int CD_status;     /* first two bytes of the last status */
extern int CD_status1;
extern int CD_nopen;      /* how often the cover was opened */
extern u_char CD_mode;    /* last parameter of CdlSetmode */
extern u_char CD_com;     /* last command */
extern u_char CD_pos[];   /* last parameter of CdlSetloc */
extern char *CD_comstr[]; /* names of the commands */
extern char *CD_intstr[]; /* names of the results */

int CD_init(void);
int CD_initvol(void);
void CD_initintr(void);
void CD_flush(void);
int CD_sync(int mode, u_char *result);
int CD_ready(int mode, u_char *result);
int CD_cw(u_char com, u_char *param, u_char *result, int async);
int CD_vol(u_char *vol);
int CD_datasync(int mode);
int CD_getsector(void *madr, int size);
int CD_getsector2(void *madr, int size);

/* ---- Streaming (St...) ----
   The ring buffer has StRingSize sector headers of 32 bytes, then StRingSize
   blocks of 504 words with the data. */

/* StHEADER.id while the header is in the ring */
#define StFREE 0
#define StLOOPEND 1  /* no sectors behind this one, go on at index 0 */
#define StCOMPLETE 2 /* the whole frame is there */
#define StBUSY 3     /* sector is there, frame not complete */
#define StLOCK 4     /* given out by StGetNext, until StFreeRing */

/* StHEADER.id on the disc */
#define StSECTOR_ID 0x160

/* number of data words of a sector */
#define StSECTOR_WORDS 504

extern StHEADER *StRingAddr;
extern u_long StRingSize;
extern int StRingIdx1;          /* where the next sector goes */
extern int StRingIdx3;          /* next frame for StGetNext */
/* StRingIdx2, the first sector of the frame being read, is declared by the
   files: stclearring.c needs it volatile, stinterrupt.c not */

extern int StMode;              /* 0: the file has sectors with subheaders (2340 bytes) */
extern int StRgb24;             /* 24-bit pictures */
extern u_long StStartFrame;     /* StSetMask */
extern u_long StEndFrame;
extern u_long StSTART_FLAG;     /* 1: waiting for StStartFrame */
extern int StCurChannel;        /* channel of this frame and of the next one */
extern int StCHANNEL;
extern u_long Stframe_no;       /* frame being read, 0: none */
extern short Stsector_offset;   /* its next sector */
extern int StFinalSector;       /* 1: its last sector is being transferred */
extern int StCdIntrFlag;        /* 1: a sector was lost because the MDEC was busy */
extern u_char *StEmu_Addr;      /* stream in memory instead of the CD, or 0 */
extern void (*StFunc1)(void);   /* StSetStream: frame complete */
extern void (*StFunc2)(void);   /* StSetStream: end frame reached, or without one the end of the ring */

void init_ring_status(int start, u_long n);
void data_ready_callback(void);

#endif /* LIBCD_INT_H */
