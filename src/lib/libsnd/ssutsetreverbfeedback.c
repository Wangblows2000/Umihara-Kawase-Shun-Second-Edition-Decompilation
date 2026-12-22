/* libsnd ssutsetreverbfeedback.c: feedback of the echo reverb type */

#include "libsnd/libsnd_int.h"

void SsUtSetReverbFeedback(short feedback)
{
    _svm_rattr.mask = SPU_REV_FEEDBACK;
    _svm_rattr.feedback = feedback;
    SpuSetReverbModeParam(&_svm_rattr);
}
