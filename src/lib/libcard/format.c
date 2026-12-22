#include "lib.h"

/* _card_format: clears the 15 directory frames, the 20 broken-sector frames and
   the MC header frame, reads frame 0 back and loads the card (_card_load). */
typedef struct {
    int attr;
    int size;
    u_short next;
    char pad[22];
} CARD_DIR;
extern u_char _card_buf[];
extern CARD_DIR _card_dir[];
extern int _card_broken[];
extern char *bzero(char *s, int n);
extern void _new_card(void);
extern int _card_write(long chan, long block, u_char *buf);
extern int _card_read(long chan, long block, u_char *buf);
extern int _card_load(long chan);
extern int _card_status(long chan);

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
