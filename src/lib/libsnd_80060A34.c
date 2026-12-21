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


/* SpuSetCommonAttr (switch jump tables jtbl_800115EC/jtbl_8001160C are in asm/lib/rodata.s) */
#ifdef NON_MATCHING
void func_80060AF4(SpuCommonAttr *attr)
{
    short vol_l = 0;
    short vol_r = 0;
    u_long mask;
    int all;
    long vmode;

    mask = attr->mask;
    all = (mask == 0);
    if (all || (mask & 1)) {
        if (all || (mask & 4)) {
            switch (attr->mvolmode.left) {
            case 1:
                vmode = 0x8000;
                break;
            case 2:
                vmode = 0x9000;
                break;
            case 3:
                vmode = 0xA000;
                break;
            case 4:
                vmode = 0xB000;
                break;
            case 5:
                vmode = 0xC000;
                break;
            case 6:
                vmode = 0xD000;
                break;
            case 7:
                vmode = 0xE000;
                break;
            case 0:
            default:
                vol_l = attr->mvol.left;
                vmode = 0;
                break;
            }
        } else {
            vol_l = attr->mvol.left;
            vmode = 0;
        }
        if (vmode) {
            if (attr->mvol.left >= 0x80) {
                vol_l = 0x7F;
            } else if (attr->mvol.left < 0) {
                vol_l = 0;
            } else {
                vol_l = attr->mvol.left;
            }
        }
        D_8007E798->mvolL = (vol_l & 0x7FFF) | vmode;
    }
    if (all || (mask & 2)) {
        if (all || (mask & 8)) {
            switch (attr->mvolmode.right) {
            case 1:
                vmode = 0x8000;
                break;
            case 2:
                vmode = 0x9000;
                break;
            case 3:
                vmode = 0xA000;
                break;
            case 4:
                vmode = 0xB000;
                break;
            case 5:
                vmode = 0xC000;
                break;
            case 6:
                vmode = 0xD000;
                break;
            case 7:
                vmode = 0xE000;
                break;
            case 0:
            default:
                vol_r = attr->mvol.right;
                vmode = 0;
                break;
            }
        } else {
            vol_r = attr->mvol.right;
            vmode = 0;
        }
        if (vmode) {
            if (attr->mvol.right >= 0x80) {
                vol_r = 0x7F;
            } else if (attr->mvol.right < 0) {
                vol_r = 0;
            } else {
                vol_r = attr->mvol.right;
            }
        }
        D_8007E798->mvolR = (vol_r & 0x7FFF) | vmode;
    }
    if (all || (mask & 0x40)) {
        D_8007E798->cd_volL = attr->cd.volume.left;
    }
    if (all || (mask & 0x80)) {
        D_8007E798->cd_volR = attr->cd.volume.right;
    }
    if (all || (mask & 0x400)) {
        D_8007E798->ex_volL = attr->ext.volume.left;
    }
    if (all || (mask & 0x800)) {
        D_8007E798->ex_volR = attr->ext.volume.right;
    }
    if (all || (mask & 0x100)) {
        if (attr->cd.reverb == 0) {
            D_8007E798->spucnt &= ~4;
        } else {
            D_8007E798->spucnt |= 4;
        }
    }
    if (all || (mask & 0x200)) {
        if (attr->cd.mix == 0) {
            D_8007E798->spucnt &= ~1;
        } else {
            D_8007E798->spucnt |= 1;
        }
    }
    if (all || (mask & 0x1000)) {
        if (attr->ext.reverb == 0) {
            D_8007E798->spucnt &= ~8;
        } else {
            D_8007E798->spucnt |= 8;
        }
    }
    if (all || (mask & 0x2000)) {
        if (attr->ext.mix == 0) {
            D_8007E798->spucnt &= ~2;
        } else {
            D_8007E798->spucnt |= 2;
        }
    }
}
#else
INCLUDE_RODATA("asm/nonmatchings/lib/libsnd_80060A34", jtbl_800115EC);

INCLUDE_RODATA("asm/nonmatchings/lib/libsnd_80060A34", jtbl_8001160C);

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80060A34", func_80060AF4);
#endif
