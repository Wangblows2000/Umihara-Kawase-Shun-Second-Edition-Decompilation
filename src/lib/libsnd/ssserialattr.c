/* libsnd ssserialattr.c: SsSetSerialAttr, and SpuSetCommonAttr of libspu */

#include "libspu/libspu_int.h"
#include "psyq/libsnd.h"

/* s_num: SS_SERIAL_A (CD) or SS_SERIAL_B (external input); attr: SS_MIX or SS_REV; mode: SS_SON or SS_SOFF */
void SsSetSerialAttr(char s_num, char attr, char mode)
{
    SpuCommonAttr c_attr;

    if (s_num == SS_SERIAL_A) {
        if (attr == SS_MIX) {
            c_attr.mask = SPU_COMMON_CDMIX;
            c_attr.cd.mix = mode;
        }
        if (attr == SS_REV) {
            c_attr.mask = SPU_COMMON_CDREV;
            c_attr.cd.reverb = mode;
        }
    }
    if (s_num == SS_SERIAL_B) {
        if (attr == SS_MIX) {
            c_attr.mask = SPU_COMMON_EXTMIX;
            c_attr.ext.mix = mode;
        }
        if (attr == SS_REV) {
            c_attr.mask = SPU_COMMON_EXTREV;
            c_attr.ext.reverb = mode;
        }
    }
    SpuSetCommonAttr(&c_attr);
}

/* Main volume, and the volumes, mixing and reverb of the CD and the external
   input; attr->mask: SPU_COMMON_*, 0 = all */
void SpuSetCommonAttr(SpuCommonAttr *attr)
{
    short vol_l = 0;
    short vol_r = 0;
    u_long mask;
    int all;
    long vmode; /* bits of the register for a volume sweep, 0 = fixed volume */

    mask = attr->mask;
    all = (mask == 0);
    if (all || (mask & SPU_COMMON_MVOLL)) {
        if (all || (mask & SPU_COMMON_MVOLMODEL)) {
            switch (attr->mvolmode.left) {
            case SPU_VOICE_LINEARIncN:
                vmode = 0x8000;
                break;
            case SPU_VOICE_LINEARIncR:
                vmode = 0x9000;
                break;
            case SPU_VOICE_LINEARDecN:
                vmode = 0xA000;
                break;
            case SPU_VOICE_LINEARDecR:
                vmode = 0xB000;
                break;
            case SPU_VOICE_EXPIncN:
                vmode = 0xC000;
                break;
            case SPU_VOICE_EXPIncR:
                vmode = 0xD000;
                break;
            case SPU_VOICE_EXPDec:
                vmode = 0xE000;
                break;
            case SPU_VOICE_DIRECT:
                vol_l = attr->mvol.left;
                vmode = 0;
                break;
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
        _spu_RXX->mvolL = (vol_l & 0x7FFF) | vmode;
    }
    if (all || (mask & SPU_COMMON_MVOLR)) {
        if (all || (mask & SPU_COMMON_MVOLMODER)) {
            switch (attr->mvolmode.right) {
            case SPU_VOICE_LINEARIncN:
                vmode = 0x8000;
                break;
            case SPU_VOICE_LINEARIncR:
                vmode = 0x9000;
                break;
            case SPU_VOICE_LINEARDecN:
                vmode = 0xA000;
                break;
            case SPU_VOICE_LINEARDecR:
                vmode = 0xB000;
                break;
            case SPU_VOICE_EXPIncN:
                vmode = 0xC000;
                break;
            case SPU_VOICE_EXPIncR:
                vmode = 0xD000;
                break;
            case SPU_VOICE_EXPDec:
                vmode = 0xE000;
                break;
            case SPU_VOICE_DIRECT:
                vol_r = attr->mvol.right;
                vmode = 0;
                break;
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
        _spu_RXX->mvolR = (vol_r & 0x7FFF) | vmode;
    }
    if (all || (mask & SPU_COMMON_CDVOLL)) {
        _spu_RXX->cd_volL = attr->cd.volume.left;
    }
    if (all || (mask & SPU_COMMON_CDVOLR)) {
        _spu_RXX->cd_volR = attr->cd.volume.right;
    }
    if (all || (mask & SPU_COMMON_EXTVOLL)) {
        _spu_RXX->ex_volL = attr->ext.volume.left;
    }
    if (all || (mask & SPU_COMMON_EXTVOLR)) {
        _spu_RXX->ex_volR = attr->ext.volume.right;
    }
    if (all || (mask & SPU_COMMON_CDREV)) {
        if (attr->cd.reverb == 0) {
            _spu_RXX->spucnt &= ~SPU_CNT_CD_REV;
        } else {
            _spu_RXX->spucnt |= SPU_CNT_CD_REV;
        }
    }
    if (all || (mask & SPU_COMMON_CDMIX)) {
        if (attr->cd.mix == 0) {
            _spu_RXX->spucnt &= ~SPU_CNT_CD_MIX;
        } else {
            _spu_RXX->spucnt |= SPU_CNT_CD_MIX;
        }
    }
    if (all || (mask & SPU_COMMON_EXTREV)) {
        if (attr->ext.reverb == 0) {
            _spu_RXX->spucnt &= ~SPU_CNT_EXT_REV;
        } else {
            _spu_RXX->spucnt |= SPU_CNT_EXT_REV;
        }
    }
    if (all || (mask & SPU_COMMON_EXTMIX)) {
        if (attr->ext.mix == 0) {
            _spu_RXX->spucnt &= ~SPU_CNT_EXT_MIX;
        } else {
            _spu_RXX->spucnt |= SPU_CNT_EXT_MIX;
        }
    }
}
