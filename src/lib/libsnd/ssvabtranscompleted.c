/* libsnd ssvabtranscompleted.c: 1 if the VAB transfer is done; immediateFlag
   SS_WAIT_COMPLETED waits for it */

#include "psyq/libsnd.h"
#include "psyq/libspu.h"

short SsVabTransCompleted(short immediateFlag)
{
    return SpuIsTransferCompleted(immediateFlag);
}
