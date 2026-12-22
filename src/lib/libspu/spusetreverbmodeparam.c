/* libspu spusetreverbmodeparam.c: SpuSetReverbModeParam */

#include "libspu/libspu_int.h"

extern SPU_REV_PARAM _spu_rev_param[]; /* values for each mode */

static inline void _spu_memcpy(void *dst, void *src, long n)
{
    char *d = dst;
    char *s = src;

    while (n--) {
        *d++ = *s++;
    }
}

/* Sets mode, depth, delay and feedback of the reverb; attr->mask: SPU_REV_*, 0 =
   all. Delay and feedback work only for the modes echo and delay. A new mode sets
   the depth to 0. Returns 0, or -1 for a wrong mode or if its work area is in use. */
long SpuSetReverbModeParam(SpuReverbAttr *attr)
{
    SPU_REV_PARAM rev;
    u_long mode;
    long mask;
    long all;
    long rev_on = 0;
    long fMode = 0;
    long fDelay = 0;
    long clear = 0;
    long fFeedback = 0;
    long t;
    long d;
    long fb;

    mask = attr->mask;
    all = (mask == 0);
    rev.mask = 0;
    if (all || (mask & SPU_REV_MODE)) {
        mode = attr->mode;
        if (mode & SPU_REV_MODE_CLEAR_WA) {
            mode &= ~SPU_REV_MODE_CLEAR_WA;
            clear = 1;
        }
        if (mode >= SPU_REV_MODE_MAX || _SpuIsInAllocateArea_(_spu_rev_startaddr[mode])) {
            return -1;
        }
        fMode = 1;
        _spu_rev_attr.mode = mode;
        _spu_rev_offsetaddr = _spu_rev_startaddr[_spu_rev_attr.mode];
        _spu_memcpy(&rev, &_spu_rev_param[_spu_rev_attr.mode], sizeof(SPU_REV_PARAM));
        switch (_spu_rev_attr.mode) {
        case SPU_REV_MODE_ECHO:
            _spu_rev_attr.feedback = 0x7F;
            _spu_rev_attr.delay = 0x7F;
            break;
        case SPU_REV_MODE_DELAY:
            _spu_rev_attr.feedback = 0;
            _spu_rev_attr.delay = 0x7F;
            break;
        default:
            _spu_rev_attr.feedback = 0;
            _spu_rev_attr.delay = 0;
            break;
        }
    }
    if (all || (mask & SPU_REV_DELAYTIME)) {
        if (_spu_rev_attr.mode < SPU_REV_MODE_PIPE) {
            if (_spu_rev_attr.mode >= SPU_REV_MODE_ECHO) {
                fDelay = 1;
                if (!fMode) {
                    _spu_memcpy(&rev, &_spu_rev_param[_spu_rev_attr.mode], sizeof(SPU_REV_PARAM));
                    rev.mask = 0x0C011C00; /* the registers below */
                }
                d = attr->delay * 0x2000 / 127;
                t = attr->delay * 0x1000 / 127;
                _spu_rev_attr.delay = attr->delay;
                rev.reg[10] = d - rev.reg[0];
                rev.reg[11] = t - rev.reg[1];
                rev.reg[12] = rev.reg[13] + t;
                rev.reg[16] = rev.reg[17] + t;
                rev.reg[26] = rev.reg[28] + t;
                rev.reg[27] = rev.reg[29] + t;
            }
        }
    }
    if (all || (mask & SPU_REV_FEEDBACK)) {
        if (_spu_rev_attr.mode < SPU_REV_MODE_PIPE) {
            if (_spu_rev_attr.mode >= SPU_REV_MODE_ECHO) {
                fFeedback = 1;
                if (!fMode) {
                    if (!fDelay) {
                        _spu_memcpy(&rev, &_spu_rev_param[_spu_rev_attr.mode], sizeof(SPU_REV_PARAM));
                        rev.mask = 1 << 7;
                    } else {
                        rev.mask |= 1 << 7;
                    }
                }
                fb = attr->feedback * 0x8100 / 127;
                _spu_rev_attr.feedback = attr->feedback;
                rev.reg[7] = fb;
            }
        }
    }
    if (fMode) {
        rev_on = (_spu_RXX->spucnt >> 7) & 1;
        if (rev_on) {
            _spu_RXX->spucnt &= ~SPU_CNT_REVERB;
        }
    } else {
        if (all || (mask & SPU_REV_DEPTHL)) {
            _spu_RXX->rvolL = attr->depth.left;
            _spu_rev_attr.depth_left = attr->depth.left;
        }
        if (all || (mask & SPU_REV_DEPTHR)) {
            _spu_RXX->rvolR = attr->depth.right;
            _spu_rev_attr.depth_right = attr->depth.right;
        }
        goto set;
    }
    _spu_RXX->rvolL = 0;
    _spu_RXX->rvolR = 0;
    _spu_rev_attr.depth_left = 0;
    _spu_rev_attr.depth_right = 0;
set:
    if (fMode || fDelay || fFeedback) {
        _spu_setReverbAttr(&rev);
    }
    if (clear) {
        SpuClearReverbWorkArea(_spu_rev_attr.mode);
    }
    if (fMode) {
        _spu_FsetRXX(SPU_REG_REV_ADDR, _spu_rev_offsetaddr, 0);
        if (rev_on) {
            _spu_RXX->spucnt |= SPU_CNT_REVERB;
        }
    }
    return 0;
}
