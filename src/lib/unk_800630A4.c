#include "lib.h"

extern short _svm_damper;

void _SsVmDamperOff(void)
{
    _svm_damper = 0;
}
