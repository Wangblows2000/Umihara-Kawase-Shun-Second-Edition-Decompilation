/* libsnd ssutsetreverbdelay.c: delay of the echo and delay reverb types */

#include "libsnd/libsnd_int.h"

void SsUtSetReverbDelay(short delay)
{
    _svm_rattr.mask = SPU_REV_DELAYTIME;
    _svm_rattr.delay = delay;
    SpuSetReverbModeParam(&_svm_rattr);
}
