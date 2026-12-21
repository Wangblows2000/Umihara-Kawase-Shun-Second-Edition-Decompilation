#include "snd_int.h"

extern long D_8007E7CC; /* _spu_inTransfer */

/* _spu_setInTransfer */
void func_80063D14(long mode)
{
    if (mode == 1) {
        D_8007E7CC = 0;
    } else {
        D_8007E7CC = 1;
    }
}

extern long D_8007E7CC; /* _spu_inTransfer */

/* _spu_getInTransfer */
long func_80063D3C(void)
{
    return D_8007E7CC != 1;
}

INCLUDE_ASM("asm/nonmatchings/lib/libsnd_80063D14", func_80063D54);

extern char D_800BC934;         /* spuVmMaxVoice */
extern unsigned int D_8007E9D8; /* _snd_vmask */
void func_800650E4(u_char voice);
void func_80065124(int);

/* _SsVmKeyOff */
long func_80064270(short seq_sep_no, short vab_id, short prog, u_short note)
{
    u_char i;
    long count = 0;

    for (i = 0; i < D_800BC934; i++) {
        if (!(D_8007E9D8 & (1 << i)) && D_800BC110[i].note == note && D_800BC110[i].pg == prog
            && D_800BC110[i].seq_sep_no == seq_sep_no && D_800BC110[i].vab_id == vab_id) {
            if (D_800BC110[i].unk0 == 0xFF) {
                func_800650E4(i);
                count++;
            } else {
                D_800BC940.voice = i;
                func_80065124(0);
                count++;
            }
        }
    }
    return count;
}

void func_80063D54(short seq_sep_no, short vab_id, short prog, u_short note, u_short vol, u_short pan); /* _SsVmKeyOn */

/* SsVoKeyOn */
void func_800643D0(short vab_id, short prog, u_short note, u_short pitch, int voll, int volr)
{
    u_short vol, pan;

    if ((u_short)voll == (u_short)volr) {
        pan = 64;
        vol = voll;
    } else if ((u_short)volr < (u_short)voll) {
        pan = ((u_short)volr * 64) / (u_short)voll;
        vol = voll;
    } else {
        pan = 127 - ((u_short)voll * 64) / (u_short)volr;
        vol = volr;
    }
    func_80063D54(0x21, vab_id, prog, note, vol, pan);
}

long func_80064270(short seq_sep_no, short vab_id, short prog, u_short note); /* _SsVmKeyOff */

/* SsVoKeyOff */
void func_800644BC(short vab_id, short prog, u_short note)
{
    func_80064270(0x21, vab_id, prog, note);
}

void func_800644F0(void)
{
}
