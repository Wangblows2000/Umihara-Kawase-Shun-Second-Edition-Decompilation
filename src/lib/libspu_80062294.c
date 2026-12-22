#include "snd_int.h"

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

extern long D_8007E814;            /* _spu_rev_offsetaddr */
extern SPU_REV_ATTR D_8007E81C;    /* _spu_rev_attr.mode */
extern long D_8007E9A8[];          /* _spu_rev_startaddr */
extern SPU_REV_PARAM D_8007EE48[]; /* _spu_rev_param */
long func_8005E454(u_long addr);   /* _SpuIsInAllocateArea_ */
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
        if (mode >= 10 || func_8005E454(D_8007E9A8[mode])) {
            return -1;
        }
        fMode = 1;
        D_8007E81C.mode = mode;
        D_8007E814 = D_8007E9A8[D_8007E81C.mode];
        _spu_memcpy(&rev, &D_8007EE48[D_8007E81C.mode], sizeof(SPU_REV_PARAM));
        switch (D_8007E81C.mode) {
        case 7:
            D_8007E81C.feedback = 0x7F;
            D_8007E81C.delay = 0x7F;
            break;
        case 8:
            D_8007E81C.feedback = 0;
            D_8007E81C.delay = 0x7F;
            break;
        default:
            D_8007E81C.feedback = 0;
            D_8007E81C.delay = 0;
            break;
        }
    }
    if (all || (mask & 8)) {
        if (D_8007E81C.mode < 9) {
            if (D_8007E81C.mode >= 7) {
            fDelay = 1;
            if (!fMode) {
                _spu_memcpy(&rev, &D_8007EE48[D_8007E81C.mode], sizeof(SPU_REV_PARAM));
                rev.mask = 0x0C011C00;
            }
            d = attr->delay * 0x2000 / 127;
            t = attr->delay * 0x1000 / 127;
            D_8007E81C.delay = attr->delay;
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
        if (D_8007E81C.mode < 9) {
            if (D_8007E81C.mode >= 7) {
            fFeedback = 1;
            if (!fMode) {
                if (!fDelay) {
                    _spu_memcpy(&rev, &D_8007EE48[D_8007E81C.mode], sizeof(SPU_REV_PARAM));
                    rev.mask = 0x80;
                } else {
                    rev.mask |= 0x80;
                }
            }
            fb = attr->feedback * 0x8100 / 127;
            D_8007E81C.feedback = attr->feedback;
            rev.reg[7] = fb;
            }
        }
    }
    if (fMode) {
        rev_on = (D_8007E798->spucnt >> 7) & 1;
        if (rev_on) {
            D_8007E798->spucnt &= ~0x80;
        }
    } else {
        if (all || (mask & 2)) {
            D_8007E798->rvolL = attr->depth.left;
            D_8007E81C.depth_left = attr->depth.left;
        }
        if (all || (mask & 4)) {
            D_8007E798->rvolR = attr->depth.right;
            D_8007E81C.depth_right = attr->depth.right;
        }
        goto set;
    }
    D_8007E798->rvolL = 0;
    D_8007E798->rvolR = 0;
    D_8007E81C.depth_left = 0;
    D_8007E81C.depth_right = 0;
set:
    if (fMode || fDelay || fFeedback) {
        _spu_setReverbAttr(&rev);
    }
    if (clear) {
        SpuClearReverbWorkArea(D_8007E81C.mode);
    }
    if (fMode) {
        _spu_FsetRXX(0xD1, D_8007E814, 0);
        if (rev_on) {
            D_8007E798->spucnt |= 0x80;
        }
    }
    return 0;
}
