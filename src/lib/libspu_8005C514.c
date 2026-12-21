#include "snd_int.h"

extern long D_8007E804; /* _spu_keystat */

/* SpuGetKeyStatus: `voice + ch` (not `voice[ch]`) computes ch*16 first; that also keeps the ch == -1 branch layout */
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
    vol = (D_8007E798->voice + ch)->volumex;
    if (D_8007E804 & (1 << ch)) {
        if (vol)
            return 1;
        else
            return 3;
    } else {
        if (vol)
            return 2;
        else
            return 0;
    }
}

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
