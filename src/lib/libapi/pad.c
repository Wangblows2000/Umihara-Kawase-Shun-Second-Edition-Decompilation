#include "lib.h"
#include "psyq/libapi.h"
#include "psyq/libetc.h"

/* libapi: start and stop of the memory card and controller drivers. The BIOS
   functions (names with a 2) are called through these and some kernel patches. */

/* BIOS */
void InitCARD2(long val);
void StartCARD2(void);
void StopCARD2(void);
void InitPAD2(char *buf1, long size1, char *buf2, long size2);
void StartPAD2(void);
void StopPAD2(void);
void PAD_init2(void *a, void *b, void *c, void *d);

/* patches of the kernel */
void _patch_card_b0(void);
void _patch_card(void);
void _patch_card2(void);
void _copy_memcard_patch(void);
void _ExitCard(void);
void _patch_pad(void);
void _remove_ChgclrPAD(void);
void EnablePAD(void);
void DisablePAD(void);

/* entry of a kernel interrupt list (SysEnqIntRP), 0x10 bytes */
typedef struct {
    void *next;     /* 0x0 */
    int (*func1)(); /* 0x4 handler */
    int (*func2)(); /* 0x8 check: is it this interrupt? */
    int mask;       /* 0xC */
} INTRQ;

extern INTRQ _pad_intrq;
extern int _pad_active;          /* 1: InitPAD or PAD_init was called */
extern volatile short *_joy_reg; /* registers: controller port */
extern volatile int *_intr_reg;  /* [0] I_STAT, [1] I_MASK */

int _get_pad_active(void);
int _patch_pad_intr(void);
int _remove_pad_intr(void);
int _pad_intr_handler(void);
int _pad_intr_check(void);

void InitCARD(long val)
{
    int s;

    ChangeClearPad(0);
    VSync(0);
    s = EnterCriticalSection();
    if (_get_pad_active() == 0)
        val = 0;
    InitCARD2(val);
    _copy_memcard_patch();
    _patch_card();
    _patch_card2();
    _patch_card_b0();
    if (s == 1)
        ExitCriticalSection();
}

int StartCARD(void)
{
    int s;

    s = EnterCriticalSection();
    StartCARD2();
    ChangeClearPad(0);
    if (s == 1)
        ExitCriticalSection();
    return 0;
}

int StopCARD(void)
{
    StopCARD2();
    _ExitCard();
    return 0;
}

HANDWRITTEN_ASM(EnterCriticalSection);

HANDWRITTEN_ASM(ExitCriticalSection);

HANDWRITTEN_ASM(ChangeClearPad);

int _get_pad_active(void)
{
    return _pad_active;
}

/* PadInit (libetc/pad.c) passes only two arguments */
void PAD_init(void *a, void *b, void *c, void *d)
{
    _remove_ChgclrPAD();
    EnterCriticalSection();
    _patch_pad();
    ExitCriticalSection();
    ChangeClearPad(0);
    _patch_pad_intr();
    PAD_init2(a, b, c, d);
    _pad_active = 1;
}

void InitPAD(char *buf1, long size1, char *buf2, long size2)
{
    _remove_ChgclrPAD();
    EnterCriticalSection();
    _patch_pad();
    ExitCriticalSection();
    ChangeClearPad(0);
    _patch_pad_intr();
    InitPAD2(buf1, size1, buf2, size2);
    _pad_active = 1;
}

int StartPAD(void)
{
    StartPAD2();
    ChangeClearPad(0);
    EnablePAD();
    return 1;
}

void StopPAD(void)
{
    DisablePAD();
    StopPAD2();
    _remove_pad_intr();
    _pad_active = 0;
}

/* The original stores func1/func2 through a base register (&q.func1) but
   next/mask absolutely: those two stores come from an inlined function
   (integrate.c substitutes the constant argument into the addresses, and cse
   never rewrites a constant address). */
static inline void intrq_unlink(INTRQ *q)
{
    q->next = 0;
    q->mask = 0;
}

int _patch_pad_intr(void)
{
    EnterCriticalSection();
    _pad_intrq.func1 = _pad_intr_handler;
    _pad_intrq.func2 = _pad_intr_check;
    intrq_unlink(&_pad_intrq);
    SysDeqIntRP(1, &_pad_intrq);
    SysEnqIntRP(1, &_pad_intrq);
    ExitCriticalSection();
    return 1;
}

int _remove_pad_intr(void)
{
    EnterCriticalSection();
    SysDeqIntRP(1, &_pad_intrq);
    ExitCriticalSection();
    return 1;
}

/* pad interrupt handler (the 16-byte frame implies more unused volatile
   locals than i) */
int _pad_intr_handler(void)
{
    volatile int i, j, k;

    _joy_reg[5] = 0;
    i = 10;
    while (--i != -1)
        ;
    return 0;
}

int _pad_intr_check(void)
{
    volatile int *p = _intr_reg;
    if (p[1] & 1) {
        if (p[0] & 1)
            goto ok;
    }
    return 0;
ok:
    return 1;
}
