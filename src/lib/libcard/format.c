#include "lib.h"
#include "psyq/libapi.h"

/* libcard format.c: _card_format clears the 15 directory frames, the 20 broken-sector frames and
   the MC header frame, reads frame 0 back and loads the card (_card_load). */

/* directory frame, only the first 0x20 bytes */
typedef struct {
    int attr;     /* 0x00 0xA0: free */
    int size;     /* 0x04 */
    u_short next; /* 0x08 next block of the file, 0xFFFF: none */
    char pad[22]; /* 0x0A */
} CARD_DIR;

extern u_char _card_buf[];   /* one frame */
extern CARD_DIR _card_dir[]; /* 15 */
extern int _card_broken[];   /* 20 */

/* psyq/memory.h cannot be used: memcpy has to be the built-in function here,
   it is expanded in place */
extern char *bzero(char *s, int n);

static inline int _card_write_sum(long chan, long block, u_char *buf)
{
    u_char *p = buf;
    int retry = 0;
    u_char sum = 0;
    int i;

    for (i = 0; i < 127; i++)
        sum ^= *p++;
    *p = sum;
    for (;; retry++) {
        if (retry >= 8)
            return 0;
        _new_card();
        if (_card_write(chan, block, buf) != 1)
            return 0;
        while (!(_card_status(chan >> 4) & 1))
            ;
        return 1;
    }
}

static inline int _card_read_wait(long chan, long block, u_char *buf)
{
    bzero(buf, 0x80);
    _new_card();
    if (_card_read(chan, block, buf) != 1)
        return 0;
    while (!(_card_status(chan >> 4) & 1))
        ;
    return 1;
}

static inline int _card_load_wait(long chan)
{
    _new_card();
    if (_card_load(chan) != 1)
        return 0;
    while (!(_card_status(chan >> 4) & 1))
        ;
    return 1;
}

int _card_format(long chan)
{
    int i;

    for (i = 0; i < 15; i++) {
        bzero(_card_buf, 0x80);
        bzero((char *)&_card_dir[i], 0x20);
        _card_dir[i].attr = 0xA0;
        _card_dir[i].size = 0;
        _card_dir[i].next = 0xFFFF;
        memcpy(_card_buf, (char *)&_card_dir[i], 32);
        if (_card_write_sum(chan, i + 1, _card_buf) != 1)
            return 0;
    }
    for (i = 0; i < 20; i++) {
        _card_broken[i] = -1;
        bzero(_card_buf, 0x80);
        memcpy(_card_buf, (char *)&_card_broken[i], 4);
        if (_card_write_sum(chan, i + 16, _card_buf) != 1)
            return 0;
    }
    bzero(_card_buf, 0x80);
    _card_buf[0] = 'M';
    _card_buf[1] = 'C';
    if (_card_write_sum(chan, 0, _card_buf) != 1)
        return 0;
    if (_card_read_wait(chan, 0, _card_buf) != 1)
        return 0;
    return _card_load_wait(chan);
}
