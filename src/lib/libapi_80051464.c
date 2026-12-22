#include "lib.h"

/* libapi: memory card / pad setup wrappers */

extern int EnterCriticalSection(void);  /* EnterCriticalSection */
extern void ExitCriticalSection(void); /* ExitCriticalSection */
extern int ChangeClearPad(int);   /* ChangeClearPad */
extern int VSync(int);   /* VSync */
extern void InitCARD2(long); /* InitCARD2 */
extern void StartCARD2(void); /* StartCARD2 */
extern void StopCARD2(void); /* StopCARD2 */
extern void func_80051A44(void); /* _patch_card_b0 */
extern void func_80051B20(void); /* _patch_card */
extern void func_80051BB4(void); /* _patch_card2 */
extern void func_80051C24(void); /* _copy_memcard_patch */
extern void func_80051C64(void); /* _ExitCard */
extern void InitPAD2(void *, void *, void *, void *); /* InitPAD2 */
extern void StartPAD2(void); /* StartPAD2 */
extern void StopPAD2(void); /* StopPAD2 */
extern void PAD_init2(void *, void *, void *, void *); /* PAD_init2 */
extern int SysEnqIntRP(int, void *); /* SysEnqIntRP */
extern int SysDeqIntRP(int, void *); /* SysDeqIntRP */
extern void func_800518F4(void);
extern void func_80051908(void);
extern void func_8005191C(void); /* _patch_pad */
extern void func_800519A4(void); /* _remove_ChgclrPAD */

extern int D_8006BDE8;           /* pad patched flag */
extern volatile short *D_8006BDEC;
extern volatile int *D_8006BDF0;

typedef struct {
    void *next;
    int (*func1)();
    int (*func2)();
    int mask;
} INTRQ;

extern INTRQ D_800B7698;         /* pad interrupt queue entry */

int func_800515A0(void);
int func_80051738(void);
int func_800517B0(void);
int func_800517E8(void);
int func_80051850(void);

/* InitCARD */
void InitCARD(long val)
{
    int s;

    ChangeClearPad(0);
    VSync(0);
    s = EnterCriticalSection();
    if (func_800515A0() == 0)
        val = 0;
    InitCARD2(val);
    func_80051C24();
    func_80051B20();
    func_80051BB4();
    func_80051A44();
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
    func_80051C64();
    return 0;
}

HANDWRITTEN_ASM(EnterCriticalSection);

HANDWRITTEN_ASM(ExitCriticalSection);

HANDWRITTEN_ASM(ChangeClearPad);

int func_800515A0(void)
{
    return D_8006BDE8;
}

/* PAD_init */
void PAD_init(void *a, void *b, void *c, void *d)
{
    func_800519A4();
    EnterCriticalSection();
    func_8005191C();
    ExitCriticalSection();
    ChangeClearPad(0);
    func_80051738();
    PAD_init2(a, b, c, d);
    D_8006BDE8 = 1;
}

/* InitPAD */
void InitPAD(void *a, void *b, void *c, void *d)
{
    func_800519A4();
    EnterCriticalSection();
    func_8005191C();
    ExitCriticalSection();
    ChangeClearPad(0);
    func_80051738();
    InitPAD2(a, b, c, d);
    D_8006BDE8 = 1;
}

/* StartPAD */
int StartPAD(void)
{
    StartPAD2();
    ChangeClearPad(0);
    func_800518F4();
    return 1;
}

/* StopPAD */
void StopPAD(void)
{
    func_80051908();
    StopPAD2();
    func_800517B0();
    D_8006BDE8 = 0;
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
int func_80051738(void)
{
    EnterCriticalSection();
    D_800B7698.func1 = func_800517E8;
    D_800B7698.func2 = func_80051850;
    intrq_unlink(&D_800B7698);
    SysDeqIntRP(1, &D_800B7698);
    SysEnqIntRP(1, &D_800B7698);
    ExitCriticalSection();
    return 1;
}

/* _remove_pad_intr */
int func_800517B0(void)
{
    EnterCriticalSection();
    SysDeqIntRP(1, &D_800B7698);
    ExitCriticalSection();
    return 1;
}

/* pad interrupt handler (the 16-byte frame implies more unused volatile
   locals than i) */
int func_800517E8(void)
{
    volatile int i, j, k;

    D_8006BDEC[5] = 0;
    i = 10;
    while (--i != -1)
        ;
    return 0;
}

int func_80051850(void)
{
    volatile int *p = D_8006BDF0;
    if (p[1] & 1) {
        if (p[0] & 1)
            goto ok;
    }
    return 0;
ok:
    return 1;
}
