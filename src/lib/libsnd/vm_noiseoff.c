#include "libsnd/libsnd_int.h"

void vmNoiseOff(u_char voice)
{
    _svm_voice[voice].unk1D = 0;
    _svm_voice[voice].unk0 = 0;
    _svm_voice[voice].unk4 = 0;
}
