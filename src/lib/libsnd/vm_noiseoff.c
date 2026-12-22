/* libsnd vm_noiseoff.c: frees a noise voice */

#include "libsnd/libsnd_int.h"

void vmNoiseOff(u_char voice)
{
    _svm_voice[voice].keystat = 0;
    _svm_voice[voice].vag = 0;
    _svm_voice[voice].pitch = 0;
}
