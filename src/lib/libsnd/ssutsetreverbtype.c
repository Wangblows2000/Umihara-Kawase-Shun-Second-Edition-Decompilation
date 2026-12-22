/* libsnd ssutsetreverbtype.c: SsUtSetReverbType, SsUtGetReverbType */

#include "libsnd/libsnd_int.h"

/* type: SS_REV_TYPE_*; negative: also clears the work area. Returns the type, or -1. */
short SsUtSetReverbType(short type)
{
    int flag;
    short t;

    flag = 0;
    t = type;
    if (type < 0) {
        flag = 1;
        t = -type;
    }
    if ((u_short)t < SPU_REV_MODE_MAX) {
        _svm_rattr.mask = SPU_REV_MODE;
        if (flag) {
            _svm_rattr.mode = (short)(t | SPU_REV_MODE_CLEAR_WA);
        } else {
            _svm_rattr.mode = t;
        }
        if (t == SS_REV_TYPE_OFF) {
            SpuSetReverb(SPU_OFF);
        }
        SpuSetReverbModeParam(&_svm_rattr);
        return t;
    }
    return -1;
}

short SsUtGetReverbType(void)
{
    return _svm_rattr.mode;
}
