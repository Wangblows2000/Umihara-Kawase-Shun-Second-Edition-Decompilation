#include "snd_int.h"

extern long D_8007E808; /* _spu_trans_mode */
extern long D_8007E7B4; /* _spu_transMode */
extern u_short D_8007E7B0; /* _spu_tsa */
extern long D_8007E7D0; /* _spu_transferCallback */
extern long D_8007E7CC; /* _spu_inTransfer */
void func_8005BB28(u_char *addr, u_long size); /* _spu_write */
long func_8005BC54(long mode, long addr); /* _spu_FsetRXXa */

/* SpuSetTransferMode */
void func_80067014(long mode)
{
    long m;

    switch (mode) {
    case 0:
        m = 0;
        break;
    case 1:
        m = 1;
        break;
    default:
        m = 0;
        break;
    }
    D_8007E808 = mode;
    D_8007E7B4 = m;
}

/* SpuWritePartly */
u_long func_80067044(u_char *addr, u_long size)
{
    long tsa;

    if (size > 0x7EFF0) {
        size = 0x7EFF0;
    }
    tsa = D_8007E7B0 << D_8007E7C0;
    func_8005BB28(addr, size);
    D_8007E7B0 = func_8005BC54(-1, tsa + size);
    if (D_8007E7D0 == 0) {
        D_8007E7CC = 0;
    }
    return size;
}
