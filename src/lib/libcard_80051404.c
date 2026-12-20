#include "lib.h"

extern void func_80051454(void);                     /* _new_card */
extern int func_80051444(long chan, long block, unsigned char *buf); /* _card_write */

/* _card_clear */
int func_80051404(long chan)
{
    func_80051454();
    return func_80051444(chan, 0x3F, 0);
}
