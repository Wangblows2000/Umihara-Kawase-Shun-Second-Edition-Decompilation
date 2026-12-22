#include "libsnd/libsnd_int.h"

typedef struct {
    long mode;
    short depth_left;
    short depth_right;
    long delay;
    long feedback;
} SPU_REV_ATTR;

/* reverb register preset (_spu_rev_param entries, _spu_setReverbAttr argument) */
typedef struct {
    u_long mask;
    u_short reg[32];
} SPU_REV_PARAM;

extern long _spu_rev_offsetaddr;            /* _spu_rev_offsetaddr */
extern SPU_REV_ATTR _spu_rev_attr;    /* _spu_rev_attr.mode */
extern long _spu_rev_startaddr[];          /* _spu_rev_startaddr */
extern SPU_REV_PARAM _spu_rev_param[]; /* _spu_rev_param */
long _SpuIsInAllocateArea_(u_long addr);   /* _SpuIsInAllocateArea_ */
void _spu_setReverbAttr(SPU_REV_PARAM *param); /* _spu_setReverbAttr */
long SpuClearReverbWorkArea(u_long rev_mode);      /* SpuClearReverbWorkArea */
void _spu_FsetRXX(long idx, u_long val, long flag); /* _spu_FsetRXX */

static inline void _spu_memcpy(void *dst, void *src, long n)
{
    char *d = dst;
    char *s = src;

    while (n--) {
        *d++ = *s++;
    }
}

/* SpuSetReverbModeParam */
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
    if (all || (mask & 1)) {
        mode = attr->mode;
        if (mode & 0x100) {
            mode &= ~0x100;
            clear = 1;
        }
        if (mode >= 10 || _SpuIsInAllocateArea_(_spu_rev_startaddr[mode])) {
            return -1;
        }
        fMode = 1;
        _spu_rev_attr.mode = mode;
        _spu_rev_offsetaddr = _spu_rev_startaddr[_spu_rev_attr.mode];
        _spu_memcpy(&rev, &_spu_rev_param[_spu_rev_attr.mode], sizeof(SPU_REV_PARAM));
        switch (_spu_rev_attr.mode) {
        case 7:
            _spu_rev_attr.feedback = 0x7F;
            _spu_rev_attr.delay = 0x7F;
            break;
        case 8:
            _spu_rev_attr.feedback = 0;
            _spu_rev_attr.delay = 0x7F;
            break;
        default:
            _spu_rev_attr.feedback = 0;
            _spu_rev_attr.delay = 0;
            break;
        }
    }
    if (all || (mask & 8)) {
        if (_spu_rev_attr.mode < 9) {
            if (_spu_rev_attr.mode >= 7) {
            fDelay = 1;
            if (!fMode) {
                _spu_memcpy(&rev, &_spu_rev_param[_spu_rev_attr.mode], sizeof(SPU_REV_PARAM));
                rev.mask = 0x0C011C00;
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
    if (all || (mask & 0x10)) {
        if (_spu_rev_attr.mode < 9) {
            if (_spu_rev_attr.mode >= 7) {
            fFeedback = 1;
            if (!fMode) {
                if (!fDelay) {
                    _spu_memcpy(&rev, &_spu_rev_param[_spu_rev_attr.mode], sizeof(SPU_REV_PARAM));
                    rev.mask = 0x80;
                } else {
                    rev.mask |= 0x80;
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
            _spu_RXX->spucnt &= ~0x80;
        }
    } else {
        if (all || (mask & 2)) {
            _spu_RXX->rvolL = attr->depth.left;
            _spu_rev_attr.depth_left = attr->depth.left;
        }
        if (all || (mask & 4)) {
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
        _spu_FsetRXX(0xD1, _spu_rev_offsetaddr, 0);
        if (rev_on) {
            _spu_RXX->spucnt |= 0x80;
        }
    }
    return 0;
}
