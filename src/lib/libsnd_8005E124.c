#include "snd_int.h"

extern u_short D_8007E9E4[]; /* initial SPU volume/reverb registers */
extern long D_800BB8F0[32][16];
extern long D_800BB86C;
extern long D_800BB868;
extern long D_800BB864;
void _SsVmInit(long voices); /* _SsVmInit */

/* _SsInit */
void _SsInit(void)
{
    long i, j;
    u_short *reg = (u_short *)0x1F801D80;

    for (i = 0; i < 16; i++)
        *reg++ = D_8007E9E4[i];
    _SsVmInit(24);
    for (j = 0; j < 32; j++)
        for (i = 0; i < 16; i++)
            D_800BB8F0[j][i] = 0;
    D_800BB86C = 60;
    D_800BB868 = 0;
    D_800BB864 = 0;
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
