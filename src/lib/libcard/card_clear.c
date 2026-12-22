#include "lib.h"

extern void _new_card(void);                     /* _new_card */
extern int _card_write(long chan, long block, unsigned char *buf); /* _card_write */

/* _card_clear */
int _card_clear(long chan)
{
    _new_card();
    return _card_write(chan, 0x3F, 0);
}
