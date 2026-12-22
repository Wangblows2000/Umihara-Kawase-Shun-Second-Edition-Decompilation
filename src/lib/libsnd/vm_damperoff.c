/* libsnd vm_damperoff.c: damper pedal off */

#include "libsnd/libsnd_int.h"

void _SsVmDamperOff(void)
{
    _svm_damper = 0;
}
