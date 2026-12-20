#include "snd_int.h"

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

void func_80060AF4(SpuCommonAttr *attr); /* SpuSetCommonAttr */
long func_80060F54(SpuReverbAttr *attr); /* SpuSetReverbDepth */

/* SsSetMVol */
void func_80060E74(short voll, short volr)
{
    SpuCommonAttr attr;

    attr.mask = 3;
    attr.mvol.left = voll * 129;
    attr.mvol.right = volr * 129;
    func_80060AF4(&attr);
}

/* SsSetRVol */
void func_80060EC4(short voll, short volr)
{
    SpuReverbAttr attr;

    attr.mask = 6;
    attr.depth.left = voll * 0x7FFF / 127;
    attr.depth.right = volr * 0x7FFF / 127;
    func_80060F54(&attr);
}
