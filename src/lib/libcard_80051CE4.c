#include "lib.h"

#ifdef NON_MATCHING
/* _card_format. `u_char sum` gives the target's xor/move/sb v0 checksum loop
   (157 -> 111 raw), but it swaps s2/s3 (chan vs dir base, 51 -> 78 aligned),
   and the retval join block layout still differs. */
typedef struct {
    char d[32];
} CARD_BLK32;
typedef struct {
    char d[4];
} CARD_BLK4;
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

static inline int _card_write_sum(long chan, long block)
{
    u_char *p = D_800B7928;
    int r = 0;
    int sum = 0;
    int i;

    for (i = 0; i < 127; i++)
        sum ^= *p++;
    *p = sum;
    for (; r < 8; r++) {
        func_80051454();
        if (func_80051444(chan, block, D_800B7928) != 1)
            return 0;
        while (!(func_800520E4(chan >> 4) & 1))
            ;
        return 1;
    }
    return 0;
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
        *(CARD_BLK32 *)D_800B7928 = *(CARD_BLK32 *)&D_800B76E8[i];
        if (_card_write_sum(chan, i + 1) != 1)
            return 0;
    }
    for (i = 0; i < 20; i++) {
        D_800B78C8[i] = -1;
        func_800520A4(D_800B7928, 0x80);
        *(CARD_BLK4 *)D_800B7928 = *(CARD_BLK4 *)&D_800B78C8[i];
        if (_card_write_sum(chan, i + 16) != 1)
            return 0;
    }
    func_800520A4(D_800B7928, 0x80);
    D_800B7928[0] = 'M';
    D_800B7928[1] = 'C';
    if (_card_write_sum(chan, 0) != 1)
        return 0;
    func_800520A4(D_800B7928, 0x80);
    func_80051454();
    if (func_800520D4(chan, 0, D_800B7928) != 1)
        return 0;
    while (!(func_800520E4(chan >> 4) & 1))
        ;
    func_80051454();
    if (func_800513F4(chan) != 1)
        return 0;
    while (!(func_800520E4(chan >> 4) & 1))
        ;
    return 1;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libcard_80051CE4", func_80051CE4);
#endif
