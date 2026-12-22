#include "libsnd/libsnd_int.h"

extern SpuReverbAttr _svm_rattr;
void SpuSetReverbModeParam(SpuReverbAttr *attr);

/* SsUtSetReverbDelay */
void SsUtSetReverbDelay(short delay)
{
    _svm_rattr.mask = 8;
    _svm_rattr.delay = delay;
    SpuSetReverbModeParam(&_svm_rattr);
}
