#include "lib.h"

typedef struct {
    long mode;
    short depth_left;
    short depth_right;
    long delay;
    long feedback;
} SPU_REV_ATTR;

extern u_short D_8007E834[]; /* _spu_voice_centerNote */
extern long D_8007E80C;    /* _spu_rev_flag */
extern long D_8007E810;    /* _spu_rev_reserve_wa */
extern long D_8007E814;    /* _spu_rev_offsetaddr */
extern SPU_REV_ATTR D_8007E81C; /* _spu_rev_attr.mode */
extern long D_8007E9A8;    /* _spu_rev_startaddr */
extern long D_8007E878;    /* _spu_AllocBlockNum */
extern long D_8007E87C;    /* _spu_AllocLastNum */
extern long D_8007E880;    /* _spu_memList */
extern long D_8007E808;    /* _spu_trans_mode */
extern long D_8007E7B4;    /* _spu_transMode */
extern long D_8007E804;    /* _spu_keystat */
extern long D_8007E830;
extern long D_8007E82C;
extern long D_8007E864;
int func_8005A4D4(void);   /* ResetCallback */
void func_8005B304(long mode); /* _spu_init */
void func_8005BC10(long idx, u_long val, long flag); /* _spu_FsetRXX */
void func_8005BF2C(void);

/* _SpuInit */
void func_8005BE44(long mode)
{
    long i;

    func_8005A4D4();
    func_8005B304(mode);
    if (mode == 0) {
        for (i = 0; i < 24; i++) {
            D_8007E834[i] = 0xC000;
        }
    }
    func_8005BF2C();
    D_8007E80C = 0;
    D_8007E810 = 0;
    D_8007E81C.mode = 0;
    D_8007E81C.depth_left = 0;
    D_8007E81C.depth_right = 0;
    D_8007E81C.delay = 0;
    D_8007E81C.feedback = 0;
    D_8007E814 = D_8007E9A8;
    func_8005BC10(0xD1, D_8007E9A8, 0);
    D_8007E878 = 0;
    D_8007E87C = 0;
    D_8007E880 = 0;
    D_8007E808 = 0;
    D_8007E7B4 = 0;
    D_8007E804 = 0;
    D_8007E830 = 0;
    D_8007E82C = 0;
    D_8007E864 = 0;
}

extern long D_8007E868;
extern long D_8007E800; /* _spu_EVdma */
void func_80051564(void); /* EnterCriticalSection */
void func_80051574(void); /* ExitCriticalSection */
long func_800503F4(u_long desc, long spec, long mode, long (*func)()); /* OpenEvent */
long func_80050414(long event); /* EnableEvent */
void func_8005BFA4(void (*func)()); /* _SpuDataCallback */
void func_8005B744(void); /* _spu_FiDMA */

/* SpuStart */
void func_8005BF2C(void)
{
    if (D_8007E868 == 0) {
        D_8007E868 = 1;
        func_80051564();
        func_8005BFA4(func_8005B744);
        D_8007E800 = func_800503F4(0xF0000009, 0x20, 0x2000, 0);
        func_80050414(D_8007E800);
        func_80051574();
    }
}
