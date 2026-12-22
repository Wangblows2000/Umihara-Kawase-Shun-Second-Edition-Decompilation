/* libsnd ssinit.c: SsInit */

#include "libsnd/libsnd_int.h"
#include "psyq/libetc.h"

extern u_short _ss_spu_init[]; /* first values of the registers from mvolL on */

void _SsInit(void)
{
    long i, j;
    u_short *reg = (u_short *)0x1F801D80; /* SPU_RXX.mvolL */

    for (i = 0; i < 16; i++)
        *reg++ = _ss_spu_init[i];
    _SsVmInit(24);
    for (j = 0; j < SND_SEQ_MAX; j++)
        for (i = 0; i < 16; i++)
            _SsMarkCallback[j][i] = 0;
    VBLANK_MINUS = 60;
    _snd_openflag = 0;
    _snd_ev_flag = 0;
}

void SsInit(void)
{
    ResetCallback();
    SpuInit();
    SpuClearReverbWorkArea(SPU_REV_MODE_ECHO);
    _SsInit();
}
