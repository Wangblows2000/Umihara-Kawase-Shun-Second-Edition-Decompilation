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

/* SsSetSerialAttr */
void func_80060A34(char s_num, char attr, char mode)
{
    SpuCommonAttr c_attr;

    if (s_num == 0) {
        if (attr == 0) {
            c_attr.mask = 0x200;
            c_attr.cd.mix = mode;
        }
        if (attr == 1) {
            c_attr.mask = 0x100;
            c_attr.cd.reverb = mode;
        }
    }
    if (s_num == 1) {
        if (attr == 0) {
            c_attr.mask = 0x2000;
            c_attr.ext.mix = mode;
        }
        if (attr == 1) {
            c_attr.mask = 0x1000;
            c_attr.ext.reverb = mode;
        }
    }
    func_80060AF4(&c_attr);
}

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80060A34", func_80060AF4);
