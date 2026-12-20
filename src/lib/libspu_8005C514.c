#include "snd_int.h"

extern long D_8007E804; /* _spu_keystat */

/* SpuGetKeyStatus; 10 diffs: the ch == -1 test is inverted (beq to return) and the keystat branch slot stays empty */
#ifdef NON_MATCHING
long func_8005C514(u_long voice_bit)
{
    long ch = -1;
    long i;
    u_short vol;

    for (i = 0; i < 24; i++) {
        if (voice_bit & (1 << i)) {
            ch = i;
            break;
        }
    }
    if (ch == -1)
        return -1;
    vol = D_8007E798->voice[ch].volumex;
    if (!(D_8007E804 & (1 << ch))) {
        if (vol)
            return 2;
        return 0;
    }
    if (vol)
        return 1;
    return 3;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005C514", func_8005C514);
#endif

void func_8005C744(void *attr); /* SpuSetVoiceAttr */
void func_8005C354(long on_off, u_long voice_bit); /* SpuSetKey */

/* SpuSetKeyOnWithAttr */
void func_8005C5A4(u_long *attr)
{
    func_8005C744(attr);
    func_8005C354(1, attr[0]);
}

extern long D_8007E7D0; /* _spu_transferCallback */
extern long D_8007E7CC; /* _spu_inTransfer */
void func_8005BB28(u_char *addr, u_long size); /* _spu_write */

/* SpuWrite */
u_long func_8005C5D4(u_char *addr, u_long size)
{
    if (size > 0x7EFF0) {
        size = 0x7EFF0;
    }
    func_8005BB28(addr, size);
    if (D_8007E7D0 == 0) {
        D_8007E7CC = 0;
    }
    return size;
}
