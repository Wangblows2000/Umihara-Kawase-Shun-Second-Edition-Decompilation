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
int ResetCallback(void);   /* ResetCallback */
void _spu_init(long mode); /* _spu_init */
void _spu_FsetRXX(long idx, u_long val, long flag); /* _spu_FsetRXX */
void SpuStart(void);

/* _SpuInit */
void _SpuInit(long mode)
{
    long i;

    ResetCallback();
    _spu_init(mode);
    if (mode == 0) {
        for (i = 0; i < 24; i++) {
            D_8007E834[i] = 0xC000;
        }
    }
    SpuStart();
    D_8007E80C = 0;
    D_8007E810 = 0;
    D_8007E81C.mode = 0;
    D_8007E81C.depth_left = 0;
    D_8007E81C.depth_right = 0;
    D_8007E81C.delay = 0;
    D_8007E81C.feedback = 0;
    D_8007E814 = D_8007E9A8;
    _spu_FsetRXX(0xD1, D_8007E9A8, 0);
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
void EnterCriticalSection(void); /* EnterCriticalSection */
void ExitCriticalSection(void); /* ExitCriticalSection */
long OpenEvent(u_long desc, long spec, long mode, long (*func)()); /* OpenEvent */
long EnableEvent(long event); /* EnableEvent */
void _SpuDataCallback(void (*func)()); /* _SpuDataCallback */
void _spu_FiDMA(void); /* _spu_FiDMA */

/* SpuStart */
void SpuStart(void)
{
    if (D_8007E868 == 0) {
        D_8007E868 = 1;
        EnterCriticalSection();
        _SpuDataCallback(_spu_FiDMA);
        D_8007E800 = OpenEvent(0xF0000009, 0x20, 0x2000, 0);
        EnableEvent(D_8007E800);
        ExitCriticalSection();
    }
}
