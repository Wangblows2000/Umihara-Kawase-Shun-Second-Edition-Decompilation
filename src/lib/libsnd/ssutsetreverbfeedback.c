#include "libsnd/libsnd_int.h"

extern SpuReverbAttr _svm_rattr;
void SpuSetReverbModeParam(SpuReverbAttr *attr);

/* SsUtSetReverbFeedback */
void SsUtSetReverbFeedback(short feedback)
{
    _svm_rattr.mask = 0x10;
    _svm_rattr.feedback = feedback;
    SpuSetReverbModeParam(&_svm_rattr);
}
