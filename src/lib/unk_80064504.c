#include "snd_int.h"

extern char D_800BC934;         /* spuVmMaxVoice */
extern unsigned int D_8007E9D8; /* _snd_vmask */

/* _SsVmAlloc */
u_char func_80064504(void)
{
    u_char i;
    u_char found;
    u_char cand;
    u_char cnt;
    u_short minvol;
    u_short age;
    u_short prior;

    found = 99;
    minvol = 0xFFFF;
    cnt = 0;
    age = 0;
    cand = 99;
    prior = D_800BC940.prior;
    for (i = 0; i < D_800BC934; i++) {
        if (!(D_8007E9D8 & (1 << i))) {
            if (D_800BC110[i].unk1D == 0 && (u_short)D_800BC110[i].unk6 == 0) {
                found = i;
                break;
            }
            if (D_800BC110[i].prior < prior) {
                prior = D_800BC110[i].prior;
                cand = i;
                minvol = D_800BC110[i].unk6;
                age = D_800BC110[i].unk2;
                cnt = 1;
            } else if (D_800BC110[i].prior == prior) {
                cnt++;
                if ((u_short)D_800BC110[i].unk6 < minvol) {
                    age = D_800BC110[i].unk2;
                    minvol = D_800BC110[i].unk6;
                    cand = i;
                } else if ((u_short)D_800BC110[i].unk6 == minvol) {
                    if (age < D_800BC110[i].unk2) {
                        age = D_800BC110[i].unk2;
                        cand = i;
                    }
                }
            }
        }
    }
    if (found == 99) {
        found = cand;
        if (cnt == 0) {
            found = D_800BC934;
        }
    }
    if (found < D_800BC934) {
        for (i = 0; i < D_800BC934; i++) {
            if (!(D_8007E9D8 & (1 << i))) {
                D_800BC110[i].unk2 = D_800BC110[i].unk2 + 1;
            }
        }
        D_800BC110[found].unk2 = 0;
        D_800BC110[found].prior = D_800BC940.prior;
        D_800BC110[found].unk2A = 0;
        D_800BC110[found].unk1E = 0;
    }
    return found;
}

INCLUDE_ASM("asm/nonmatchings/lib/unk_80064504", func_80064774);
