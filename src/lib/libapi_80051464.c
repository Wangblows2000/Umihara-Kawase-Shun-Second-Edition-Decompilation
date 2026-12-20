#include "lib.h"

/* libapi: memory card / pad setup wrappers */

extern int func_80051564(void);  /* EnterCriticalSection */
extern void func_80051574(void); /* ExitCriticalSection */
extern int func_80051584(int);   /* ChangeClearPad */
extern int func_8005A2B4(int);   /* VSync */
extern void func_80051A14(long); /* InitCARD2 */
extern void func_80051A24(void); /* StartCARD2 */
extern void func_80051A34(void); /* StopCARD2 */
extern void func_80051A44(void); /* _patch_card_b0 */
extern void func_80051B20(void); /* _patch_card */
extern void func_80051BB4(void); /* _patch_card2 */
extern void func_80051C24(void); /* _copy_memcard_patch */
extern void func_80051C64(void); /* _ExitCard */
extern void func_80051894(void *, void *, void *, void *); /* InitPAD2 */
extern void func_800518A4(void); /* StartPAD2 */
extern void func_800518B4(void); /* StopPAD2 */
extern void func_800518C4(void *, void *, void *, void *); /* PAD_init2 */
extern int func_800518D4(int, void *); /* SysEnqIntRP */
extern int func_800518E4(int, void *); /* SysDeqIntRP */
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
void func_80051464(long val)
{
    int s;

    func_80051584(0);
    func_8005A2B4(0);
    s = func_80051564();
    if (func_800515A0() == 0)
        val = 0;
    func_80051A14(val);
    func_80051C24();
    func_80051B20();
    func_80051BB4();
    func_80051A44();
    if (s == 1)
        func_80051574();
}

/* StartCARD */
int func_800514F4(void)
{
    int s;

    s = func_80051564();
    func_80051A24();
    func_80051584(0);
    if (s == 1)
        func_80051574();
    return 0;
}

/* StopCARD */
int func_8005153C(void)
{
    func_80051A34();
    func_80051C64();
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/lib/libapi_80051464", func_80051564);

INCLUDE_ASM("asm/nonmatchings/lib/libapi_80051464", func_80051574);

INCLUDE_ASM("asm/nonmatchings/lib/libapi_80051464", func_80051584);

int func_800515A0(void)
{
    return D_8006BDE8;
}

/* PAD_init */
void func_800515B0(void *a, void *b, void *c, void *d)
{
    func_800519A4();
    func_80051564();
    func_8005191C();
    func_80051574();
    func_80051584(0);
    func_80051738();
    func_800518C4(a, b, c, d);
    D_8006BDE8 = 1;
}

/* InitPAD */
void func_80051640(void *a, void *b, void *c, void *d)
{
    func_800519A4();
    func_80051564();
    func_8005191C();
    func_80051574();
    func_80051584(0);
    func_80051738();
    func_80051894(a, b, c, d);
    D_8006BDE8 = 1;
}

/* StartPAD */
int func_800516D0(void)
{
    func_800518A4();
    func_80051584(0);
    func_800518F4();
    return 1;
}

/* StopPAD */
void func_80051700(void)
{
    func_80051908();
    func_800518B4();
    func_800517B0();
    D_8006BDE8 = 0;
}

#ifdef NON_MATCHING
/* _patch_pad_intr: the original stores func1/func2 through a base register
   (&q.func1) and passes base - 4, but stores next/mask absolutely; here CSE
   also turns the next store into -4(base) */
int func_80051738(void)
{
    int (**p)() = &D_800B7698.func1;

    func_80051564();
    p[0] = func_800517E8;
    p[1] = func_80051850;
    D_800B7698.next = 0;
    D_800B7698.mask = 0;
    func_800518E4(1, &D_800B7698);
    func_800518D4(1, &D_800B7698);
    func_80051574();
    return 1;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libapi_80051464", func_80051738);
#endif

/* _remove_pad_intr */
int func_800517B0(void)
{
    func_80051564();
    func_800518E4(1, &D_800B7698);
    func_80051574();
    return 1;
}

#ifdef NON_MATCHING
/* pad interrupt handler: only the frame differs (original 16 bytes, one
   volatile int at 0(sp); this cc1 allocates 8) */
int func_800517E8(void)
{
    volatile int i;

    D_8006BDEC[5] = 0;
    i = 10;
    while (--i != -1)
        ;
    return 0;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libapi_80051464", func_800517E8);
#endif

#ifdef NON_MATCHING
/* pad interrupt verifier: this cc1 folds `if (x & 1) return 1; return 0;`
   into returning x & 1 */
int func_80051850(void)
{
    volatile int *p = D_8006BDF0;

    if (!(p[1] & 1))
        return 0;
    if (p[0] & 1)
        return 1;
    return 0;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libapi_80051464", func_80051850);
#endif
