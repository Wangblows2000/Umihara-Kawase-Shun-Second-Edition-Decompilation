#include "lib.h"

/* libapi: memory card / pad setup wrappers */

extern int EnterCriticalSection(void);  /* EnterCriticalSection */
extern void ExitCriticalSection(void); /* ExitCriticalSection */
extern int ChangeClearPad(int);   /* ChangeClearPad */
extern int VSync(int);   /* VSync */
extern void InitCARD2(long); /* InitCARD2 */
extern void StartCARD2(void); /* StartCARD2 */
extern void StopCARD2(void); /* StopCARD2 */
extern void _patch_card_b0(void); /* _patch_card_b0 */
extern void _patch_card(void); /* _patch_card */
extern void _patch_card2(void); /* _patch_card2 */
extern void _copy_memcard_patch(void); /* _copy_memcard_patch */
extern void _ExitCard(void); /* _ExitCard */
extern void InitPAD2(void *, void *, void *, void *); /* InitPAD2 */
extern void StartPAD2(void); /* StartPAD2 */
extern void StopPAD2(void); /* StopPAD2 */
extern void PAD_init2(void *, void *, void *, void *); /* PAD_init2 */
extern int SysEnqIntRP(int, void *); /* SysEnqIntRP */
extern int SysDeqIntRP(int, void *); /* SysDeqIntRP */
extern void EnablePAD(void);
extern void DisablePAD(void);
extern void _patch_pad(void); /* _patch_pad */
extern void _remove_ChgclrPAD(void); /* _remove_ChgclrPAD */

extern int _pad_active;           /* pad patched flag */
extern volatile short *_joy_reg;
extern volatile int *_intr_reg;

typedef struct {
    void *next;
    int (*func1)();
    int (*func2)();
    int mask;
} INTRQ;

extern INTRQ _pad_intrq;         /* pad interrupt queue entry */

int _get_pad_active(void);
int _patch_pad_intr(void);
int _remove_pad_intr(void);
int _pad_intr_handler(void);
int _pad_intr_check(void);

/* InitCARD */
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

/* StartCARD */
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

/* StopCARD */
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

/* PAD_init */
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

/* InitPAD */
void InitPAD(void *a, void *b, void *c, void *d)
{
    _remove_ChgclrPAD();
    EnterCriticalSection();
    _patch_pad();
    ExitCriticalSection();
    ChangeClearPad(0);
    _patch_pad_intr();
    InitPAD2(a, b, c, d);
    _pad_active = 1;
}

/* StartPAD */
int StartPAD(void)
{
    StartPAD2();
    ChangeClearPad(0);
    EnablePAD();
    return 1;
}

/* StopPAD */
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

/* _patch_pad_intr */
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

/* _remove_pad_intr */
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
