#include "lib.h"

typedef struct {
    long mode;
    short depth_left;
    short depth_right;
    long delay;
    long feedback;
} SPU_REV_ATTR;

extern u_short _spu_voice_centerNote[]; /* _spu_voice_centerNote */
extern long _spu_rev_flag;    /* _spu_rev_flag */
extern long _spu_rev_reserve_wa;    /* _spu_rev_reserve_wa */
extern long _spu_rev_offsetaddr;    /* _spu_rev_offsetaddr */
extern SPU_REV_ATTR _spu_rev_attr; /* _spu_rev_attr.mode */
extern long _spu_rev_startaddr;    /* _spu_rev_startaddr */
extern long _spu_AllocBlockNum;    /* _spu_AllocBlockNum */
extern long _spu_AllocLastNum;    /* _spu_AllocLastNum */
extern long _spu_memList;    /* _spu_memList */
extern long _spu_trans_mode;    /* _spu_trans_mode */
extern long _spu_transMode;    /* _spu_transMode */
extern long _spu_keystat;    /* _spu_keystat */
extern long _spu_RQmask;
extern long _spu_RQvoice;
extern long _spu_env;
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
            _spu_voice_centerNote[i] = 0xC000;
        }
    }
    SpuStart();
    _spu_rev_flag = 0;
    _spu_rev_reserve_wa = 0;
    _spu_rev_attr.mode = 0;
    _spu_rev_attr.depth_left = 0;
    _spu_rev_attr.depth_right = 0;
    _spu_rev_attr.delay = 0;
    _spu_rev_attr.feedback = 0;
    _spu_rev_offsetaddr = _spu_rev_startaddr;
    _spu_FsetRXX(0xD1, _spu_rev_startaddr, 0);
    _spu_AllocBlockNum = 0;
    _spu_AllocLastNum = 0;
    _spu_memList = 0;
    _spu_trans_mode = 0;
    _spu_transMode = 0;
    _spu_keystat = 0;
    _spu_RQmask = 0;
    _spu_RQvoice = 0;
    _spu_env = 0;
}

extern long _spu_isCalled;
extern long _spu_EVdma; /* _spu_EVdma */
void EnterCriticalSection(void); /* EnterCriticalSection */
void ExitCriticalSection(void); /* ExitCriticalSection */
long OpenEvent(u_long desc, long spec, long mode, long (*func)()); /* OpenEvent */
long EnableEvent(long event); /* EnableEvent */
void _SpuDataCallback(void (*func)()); /* _SpuDataCallback */
void _spu_FiDMA(void); /* _spu_FiDMA */

/* SpuStart */
void SpuStart(void)
{
    if (_spu_isCalled == 0) {
        _spu_isCalled = 1;
        EnterCriticalSection();
        _SpuDataCallback(_spu_FiDMA);
        _spu_EVdma = OpenEvent(0xF0000009, 0x20, 0x2000, 0);
        EnableEvent(_spu_EVdma);
        ExitCriticalSection();
    }
}
