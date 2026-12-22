/* libapi pad.c: start and stop of the memory card and controller drivers. The BIOS functions
   (names with a 2) are called through these and some patches of the kernel. */

#include "lib.h"
#include "psyq/libapi.h"
#include "psyq/libetc.h"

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

/* entry of an interrupt list of the kernel (SysEnqIntRP), 0x10 bytes */
typedef struct {
    void *next;     /* 0x0 */
    int (*func1)(); /* 0x4 handler */
    int (*func2)(); /* 0x8 check: is it this interrupt? */
    int mask;       /* 0xC */
} INTRQ;

extern INTRQ _pad_intrq;
extern int _pad_active;          /* 1 from InitPAD or PAD_init until StopPAD */
extern volatile short *_joy_reg; /* registers: controller port */
extern volatile int *_intr_reg;  /* [0] I_STAT, [1] I_MASK */

int _get_pad_active(void);
int _patch_pad_intr(void);
int _remove_pad_intr(void);
int _pad_intr_handler(void);
int _pad_intr_check(void);

/* val 1: controllers are used too; becomes 0 if their driver is not active */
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

/* for PadInit, which passes only two arguments */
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

/* two buffers for the data of the controllers and their sizes */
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

/* inline function: the code for next and mask differs from that for func1 and func2 */
static inline void intrq_unlink(INTRQ *q)
{
    q->next = 0;
    q->mask = 0;
}

/* puts _pad_intrq into the interrupt list 1 of the kernel */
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

/* resets the control register of the port and waits a moment */
int _pad_intr_handler(void)
{
    volatile int i, j, k; /* j and k are not used, but take space in the frame */

    _joy_reg[5] = 0; /* control register */
    i = 10;
    while (--i != -1)
        ;
    return 0;
}

/* is it the vertical blank interrupt? */
int _pad_intr_check(void)
{
    volatile int *p = _intr_reg;
    if (p[1] & (1 << INT_VBLANK)) {
        if (p[0] & (1 << INT_VBLANK))
            goto ok;
    }
    return 0;
ok:
    return 1;
}
