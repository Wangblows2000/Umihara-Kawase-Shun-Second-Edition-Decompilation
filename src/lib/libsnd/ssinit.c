#include "libsnd/libsnd_int.h"

extern u_short _ss_spu_init[]; /* initial SPU volume/reverb registers */
extern long _SsMarkCallback[32][16];
extern long VBLANK_MINUS;
extern long _snd_openflag;
extern long _snd_ev_flag;
void _SsVmInit(long voices); /* _SsVmInit */

/* _SsInit */
void _SsInit(void)
{
    long i, j;
    u_short *reg = (u_short *)0x1F801D80;

    for (i = 0; i < 16; i++)
        *reg++ = _ss_spu_init[i];
    _SsVmInit(24);
    for (j = 0; j < 32; j++)
        for (i = 0; i < 16; i++)
            _SsMarkCallback[j][i] = 0;
    VBLANK_MINUS = 60;
    _snd_openflag = 0;
    _snd_ev_flag = 0;
}

int ResetCallback(void);
void SpuInit(void);
void SpuClearReverbWorkArea(long mode);

/* SsInit */
void SsInit(void)
{
    ResetCallback();
    SpuInit();
    SpuClearReverbWorkArea(7);
    _SsInit();
}
