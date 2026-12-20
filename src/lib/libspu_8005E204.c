#include "lib.h"

void func_8005BE44(long mode); /* _SpuInit */

/* SpuInit */
void func_8005E204(void)
{
    func_8005BE44(0);
}

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005E204", func_8005E224);
