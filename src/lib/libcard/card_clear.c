/* libcard _card_clear: accepts a changed card, by a write to a block that nobody uses */

#include "lib.h"
#include "psyq/libapi.h"

int _card_clear(long chan)
{
    _new_card();
    return _card_write(chan, 0x3F, 0);
}
