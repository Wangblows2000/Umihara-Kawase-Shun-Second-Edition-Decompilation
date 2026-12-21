#include "lib.h"

/* _card_format: clears the 15 directory frames, the 20 broken-sector frames and
   the MC header frame, reads frame 0 back and loads the card (_card_load). */
typedef struct {
    int attr;
    int size;
    u_short next;
    char pad[22];
} CARD_DIR;
extern u_char D_800B7928[];
extern CARD_DIR D_800B76E8[];
extern int D_800B78C8[];
extern char *func_800520A4(char *s, int n);
extern void func_80051454(void);
extern int func_80051444(long chan, long block, u_char *buf);
extern int func_800520D4(long chan, long block, u_char *buf);
extern int func_800513F4(long chan);
extern int func_800520E4(long chan);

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
        func_80051454();
        if (func_80051444(chan, block, buf) != 1)
            return 0;
        while (!(func_800520E4(chan >> 4) & 1))
            ;
        return 1;
    }
}

static inline int _card_read_wait(long chan, long block, u_char *buf)
{
    func_800520A4(buf, 0x80);
    func_80051454();
    if (func_800520D4(chan, block, buf) != 1)
        return 0;
    while (!(func_800520E4(chan >> 4) & 1))
        ;
    return 1;
}

static inline int _card_load_wait(long chan)
{
    func_80051454();
    if (func_800513F4(chan) != 1)
        return 0;
    while (!(func_800520E4(chan >> 4) & 1))
        ;
    return 1;
}

int func_80051CE4(long chan)
{
    int i;

    for (i = 0; i < 15; i++) {
        func_800520A4(D_800B7928, 0x80);
        func_800520A4((char *)&D_800B76E8[i], 0x20);
        D_800B76E8[i].attr = 0xA0;
        D_800B76E8[i].size = 0;
        D_800B76E8[i].next = 0xFFFF;
        memcpy(D_800B7928, (char *)&D_800B76E8[i], 32);
        if (_card_write_sum(chan, i + 1, D_800B7928) != 1)
            return 0;
    }
    for (i = 0; i < 20; i++) {
        D_800B78C8[i] = -1;
        func_800520A4(D_800B7928, 0x80);
        memcpy(D_800B7928, (char *)&D_800B78C8[i], 4);
        if (_card_write_sum(chan, i + 16, D_800B7928) != 1)
            return 0;
    }
    func_800520A4(D_800B7928, 0x80);
    D_800B7928[0] = 'M';
    D_800B7928[1] = 'C';
    if (_card_write_sum(chan, 0, D_800B7928) != 1)
        return 0;
    if (_card_read_wait(chan, 0, D_800B7928) != 1)
        return 0;
    return _card_load_wait(chan);
}
