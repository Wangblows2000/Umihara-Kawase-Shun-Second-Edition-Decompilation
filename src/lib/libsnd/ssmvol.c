#include "libsnd/libsnd_int.h"

typedef struct {
    SpuVolume volume;
    long reverb;
    long mix;
} SpuExtAttr;

typedef struct {
    u_long mask;
    SpuVolume mvol;
    SpuVolume mvolmode;
    SpuVolume mvolx;
    SpuExtAttr cd;
    SpuExtAttr ext;
} SpuCommonAttr;

void SpuSetCommonAttr(SpuCommonAttr *attr); /* SpuSetCommonAttr */
long SpuSetReverbDepth(SpuReverbAttr *attr); /* SpuSetReverbDepth */

/* SsSetMVol */
void SsSetMVol(short voll, short volr)
{
    SpuCommonAttr attr;

    attr.mask = 3;
    attr.mvol.left = voll * 129;
    attr.mvol.right = volr * 129;
    SpuSetCommonAttr(&attr);
}

/* SsSetRVol */
void SsSetRVol(short voll, short volr)
{
    SpuReverbAttr attr;

    attr.mask = 6;
    attr.depth.left = voll * 0x7FFF / 127;
    attr.depth.right = volr * 0x7FFF / 127;
    SpuSetReverbDepth(&attr);
}
