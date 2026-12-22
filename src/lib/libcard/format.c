/* libcard format.c: _card_format */

#include "lib.h"
#include "psyq/libapi.h"

/* frame of the directory, only the first 0x20 bytes */
typedef struct {
    int attr;     /* 0x00 0xA0: free */
    int size;     /* 0x04 */
    u_short next; /* 0x08 next block of the file, 0xFFFF: none */
    char pad[22]; /* 0x0A */
} CARD_DIR;

#define NUM_DIR 15
#define NUM_BROKEN 20
extern u_char _card_buf[];   /* one frame, 128 bytes */
extern CARD_DIR _card_dir[]; /* NUM_DIR */
extern int _card_broken[];   /* NUM_BROKEN: sector number, -1 = none */

/* psyq/memory.h cannot be used: memcpy has to be the built-in function here,
   it is expanded in place */
extern char *bzero(char *s, int n);

/* writes one frame with its checksum */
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

/* reads one frame */
static inline int _card_read_wait(long chan, long block, u_char *buf)
{
    bzero(buf, 128);
    _new_card();
    if (_card_read(chan, block, buf) != 1)
        return 0;
    while (!(_card_status(chan >> 4) & 1))
        ;
    return 1;
}

/* loads the directory of the card */
static inline int _card_load_wait(long chan)
{
    _new_card();
    if (_card_load(chan) != 1)
        return 0;
    while (!(_card_status(chan >> 4) & 1))
        ;
    return 1;
}

/* Writes the 15 frames of the directory, the 20 frames of the list of broken
   sectors and the header, reads the header back and loads the card. Returns 1, or
   0 for an error. */
int _card_format(long chan)
{
    int i;

    for (i = 0; i < NUM_DIR; i++) {
        bzero(_card_buf, 128);
        bzero((char *)&_card_dir[i], sizeof(CARD_DIR));
        _card_dir[i].attr = 0xA0;
        _card_dir[i].size = 0;
        _card_dir[i].next = 0xFFFF;
        memcpy(_card_buf, (char *)&_card_dir[i], sizeof(CARD_DIR));
        if (_card_write_sum(chan, 1 + i, _card_buf) != 1)
            return 0;
    }
    for (i = 0; i < NUM_BROKEN; i++) {
        _card_broken[i] = -1;
        bzero(_card_buf, 128);
        memcpy(_card_buf, (char *)&_card_broken[i], sizeof(int));
        if (_card_write_sum(chan, 1 + NUM_DIR + i, _card_buf) != 1)
            return 0;
    }
    bzero(_card_buf, 128);
    _card_buf[0] = 'M';
    _card_buf[1] = 'C';
    if (_card_write_sum(chan, 0, _card_buf) != 1)
        return 0;
    if (_card_read_wait(chan, 0, _card_buf) != 1)
        return 0;
    return _card_load_wait(chan);
}
