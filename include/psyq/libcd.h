#ifndef PSYQ_LIBCD_H
#define PSYQ_LIBCD_H

/* libcd: CD-ROM access, ISO 9660 files and movie streaming (St...). */

#include "psyq/types.h"

/* position on the disc, all numbers BCD coded */
typedef struct {
    u_char minute;
    u_char second;
    u_char sector;
    u_char track;
} CdlLOC;

/* file found by CdSearchFile, 0x18 bytes */
typedef struct {
    CdlLOC pos;    /* 0x00 first sector */
    u_long size;   /* 0x04 in bytes */
    char name[16]; /* 0x08 */
} CdlFILE;

/* parameter of CdlSetfilter: plays only this file and channel of an XA track */
typedef struct {
    u_char file;
    u_char chan;
    u_short pad;
} CdlFILTER;

/* CD volume: left to left, left to right, right to right, right to left */
typedef struct {
    u_char val0;
    u_char val1;
    u_char val2;
    u_char val3;
} CdlATV;

/* callback: result code (CdlComplete ...) and the 8 result bytes */
typedef void (*CdlCB)(u_char intr, u_char *result);

/* commands of CdControl */
#define CdlNop 0x01
#define CdlSetloc 0x02
#define CdlPlay 0x03
#define CdlForward 0x04
#define CdlBackward 0x05
#define CdlReadN 0x06    /* read, with retries */
#define CdlStandby 0x07
#define CdlStop 0x08
#define CdlPause 0x09
#define CdlReset 0x0A
#define CdlMute 0x0B
#define CdlDemute 0x0C
#define CdlSetfilter 0x0D
#define CdlSetmode 0x0E
#define CdlGetparam 0x0F
#define CdlGetlocL 0x10
#define CdlGetlocP 0x11  /* result[5..7]: absolute position */
#define CdlGetTN 0x13
#define CdlGetTD 0x14
#define CdlSeekL 0x15
#define CdlSeekP 0x16
#define CdlReadS 0x1B    /* read without retries, for streams and XA */

/* mode bits of CdlSetmode, CdRead and CdRead2 */
#define CdlModeDA 0x01      /* play CD audio */
#define CdlModeAP 0x02      /* pause at the end of the track */
#define CdlModeRept 0x04    /* report the position while playing */
#define CdlModeSF 0x08      /* use the filter */
#define CdlModeSize0 0x10   /* sectors of 2328 bytes; neither bit: 2048 */
#define CdlModeSize1 0x20   /* sectors of 2340 bytes */
#define CdlModeRT 0x40      /* play XA sound */
#define CdlModeSpeed 0x80   /* double speed */
/* CdRead2 only, not sent to the drive */
#define CdlModeStream 0x100  /* streaming with the ring buffer */
#define CdlModeStream2 0x120 /* the same, sector size 2340 */

/* results of CdSync and CdReady, first argument of the callbacks */
#define CdlNoIntr 0
#define CdlDataReady 1
#define CdlComplete 2
#define CdlAcknowledge 3
#define CdlDataEnd 4
#define CdlDiskError 5

/* status byte: result[0] of most commands, CdStatus */
#define CdlStatError 0x01
#define CdlStatStandby 0x02
#define CdlStatSeekError 0x04
#define CdlStatShellOpen 0x10
#define CdlStatRead 0x20
#define CdlStatSeek 0x40
#define CdlStatPlay 0x80

/* BCD conversion, for numbers 0..99 */
#define itob(i) ((((i) / 10) << 4) + ((i) % 10))
#define btoi(b) ((((b) >> 4) * 10) + ((b) & 0xF))

/* Header of a stream sector, 0x20 bytes. StGetNext returns the one of the
   first sector of a frame; the ring buffer starts with one for each sector.
   In the ring `id` is the state of the entry (StFREE ...). */
typedef struct {
    u_short id;         /* 0x00 0x160 on the disc */
    u_short type;       /* 0x02 bits 10-14: channel */
    u_short secCount;   /* 0x04 number of this sector in the frame */
    u_short nSectors;   /* 0x06 sectors of the frame */
    u_long frameCount;  /* 0x08 frame number */
    u_long frameSize;   /* 0x0C size of the frame data */
    u_short width;      /* 0x10 picture size */
    u_short height;     /* 0x12 */
    u_long dummy1;      /* 0x14 */
    u_long dummy2;      /* 0x18 */
    CdlLOC loc;         /* 0x1C position of the sector, set by the library */
} StHEADER;

/* setup */
int CdInit(void);
int CdReset(int mode);
int CdSetDebug(int level);

/* commands; the CdControl functions return 1, or 0 for an error. CdControl waits until
   the drive has taken the command, CdControlB also for its end, CdControlF not at all.
   CdSync and CdReady with mode 0 wait, else they return 0 if there is no result yet. */
int CdControl(u_char com, u_char *param, u_char *result);
int CdControlB(u_char com, u_char *param, u_char *result);
int CdControlF(u_char com, u_char *param);
int CdSync(int mode, u_char *result);
int CdReady(int mode, u_char *result);
CdlCB CdSyncCallback(CdlCB func);
CdlCB CdReadyCallback(CdlCB func);
void CdFlush(void);
int CdMix(CdlATV *vol);

/* state */
int CdStatus(void);
int CdMode(void);
int CdLastCom(void);
CdlLOC *CdLastPos(void);
char *CdComstr(u_char com);
char *CdIntstr(u_char intr);

/* reading; the end of CdRead is asked with CdReadSync: sectors left, -1 for an error,
   mode 0 waits. CdGetSector takes words of the current sector and waits, CdGetSector2
   does not. */
int CdRead(int sectors, u_long *buf, int mode);
int CdReadSync(int mode, u_char *result);
CdlCB CdReadCallback(CdlCB func);
void CdReadBreak(void);
int CdReadMode(int mode); /* 1: the data transfers of CdRead run in the background */
int CdRead2(long mode);
int CdGetSector(void *madr, int size);
int CdGetSector2(void *madr, int size);
void *CdDataCallback(void (*func)());
int CdDataSync(int mode);

/* positions and files */
CdlLOC *CdIntToPos(int i, CdlLOC *p);
int CdPosToInt(CdlLOC *p);
CdlFILE *CdSearchFile(CdlFILE *fp, char *name);

/* streaming; see the files st*.c in src/lib/libcd */
void StSetRing(u_long *ring_addr, u_long ring_size);
void StClearRing(void);
void StUnSetRing(void);
void StSetStream(u_long mode, u_long start_frame, u_long end_frame, void (*func1)(void), void (*func2)(void));
void StSetMask(u_long mask, u_long start, u_long end);
int StGetNext(u_long **addr, u_long **header);
int StFreeRing(u_long *base);
int StGetBackloc(CdlLOC *loc);
void StCdInterrupt(void);

#endif /* PSYQ_LIBCD_H */
