/* libsnd ssmvol.c: main volume and reverb volume, 0-127 */

#include "libsnd/libsnd_int.h"

void SsSetMVol(short voll, short volr)
{
    SpuCommonAttr attr;

    attr.mask = SPU_COMMON_MVOLL | SPU_COMMON_MVOLR;
    attr.mvol.left = voll * 129; /* 127 -> 0x3FFF */
    attr.mvol.right = volr * 129;
    SpuSetCommonAttr(&attr);
}

void SsSetRVol(short voll, short volr)
{
    SpuReverbAttr attr;

    attr.mask = SPU_REV_DEPTHL | SPU_REV_DEPTHR;
    attr.depth.left = voll * 0x7FFF / 127;
    attr.depth.right = volr * 0x7FFF / 127;
    SpuSetReverbDepth(&attr);
}
