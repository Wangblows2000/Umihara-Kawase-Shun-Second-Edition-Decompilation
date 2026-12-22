#include "libsnd/libsnd_int.h"

extern SpuReverbAttr _svm_rattr;
void SpuSetReverbModeParam(SpuReverbAttr *attr);
long SpuSetReverb(long on_off); /* SpuSetReverb */

/* SsUtSetReverbType */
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
    if ((u_short)t < 10) {
        _svm_rattr.mask = 1;
        if (flag) {
            _svm_rattr.mode = (short)(t | 0x100);
        } else {
            _svm_rattr.mode = t;
        }
        if (t == 0) {
            SpuSetReverb(0);
        }
        SpuSetReverbModeParam(&_svm_rattr);
        return t;
    }
    return -1;
}

extern SpuReverbAttr _svm_rattr;

/* SsUtGetReverbType */
short SsUtGetReverbType(void)
{
    return _svm_rattr.mode;
}
