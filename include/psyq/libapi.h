#ifndef PSYQ_LIBAPI_H
#define PSYQ_LIBAPI_H

/* libapi and libcard: kernel calls, files, root counters, controllers and
   memory cards. Most functions are only a jump into the BIOS. */

#include "psyq/types.h"
#include "psyq/kernel.h"

/* events */
long OpenEvent(u_long desc, long spec, long mode, long (*func)());
long EnableEvent(long event);
long TestEvent(long event);
long WaitEvent(long event);
void DeliverEvent(u_long desc, u_long spec);

/* interrupts */
int EnterCriticalSection(void);
void ExitCriticalSection(void);
void FlushCache(void);
void HookEntryInt(int *buf);
void ResetEntryInt(void);
void ReturnFromException(void);
int SysEnqIntRP(int priority, void *entry);
int SysDeqIntRP(int priority, void *entry);
int ChangeClearPad(int val);
int ChangeClearRCnt(int rcnt, int flag);

/* root counters */
long SetRCnt(u_long spec, u_short target, long mode);
long GetRCnt(u_long spec);
long StartRCnt(u_long spec);
long StopRCnt(u_long spec);
long ResetRCnt(u_long spec);

/* files */
int open(char *name, int mode);
int close(int fd);
int lseek(int fd, int offset, int origin);
int read(int fd, void *buf, int n);
int write(int fd, void *buf, int n);
int erase(char *name);
int rename(char *from, char *to);
struct DIRENTRY *firstfile(char *name, struct DIRENTRY *dir);
struct DIRENTRY *nextfile(struct DIRENTRY *dir);
void _bu_init(void);    /* memory card file system */
void _96_init(void);    /* CD-ROM file system */
void _96_remove();       /* takes no argument, but intr.c passes one */

/* controllers: one receive buffer and its size for each port */
void InitPAD(char *buf1, long size1, char *buf2, long size2);
int StartPAD(void);
void StopPAD(void);
void PAD_init();         /* takes four arguments, but PadInit passes two */

/* memory cards; chan is port << 4 | slot */
void InitCARD(long val); /* val 1: shared with the controllers */
int StartCARD(void);
int StopCARD(void);
int _card_info(long chan);
int _card_load(long chan);
int _card_clear(long chan);
int _card_format(long chan);
int _card_status(long port);
int _card_read(long chan, long block, u_char *buf);
int _card_write(long chan, long block, u_char *buf);
void _new_card(void);    /* accept a changed card at the next access */

#endif /* PSYQ_LIBAPI_H */
