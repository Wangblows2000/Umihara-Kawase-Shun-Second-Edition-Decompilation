#include "snd_int.h"

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005C514", func_8005C514);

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
