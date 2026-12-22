#include "lib.h"

long SpuIsTransferCompleted(long flag);

/* SsVabTransCompleted */
short SsVabTransCompleted(short immediateFlag)
{
    return SpuIsTransferCompleted(immediateFlag);
}
