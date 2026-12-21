#include "snd_int.h"

extern long D_8007E804;      /* _spu_keystat */
extern volatile long D_8007E82C;      /* _spu_RQvoice */
extern volatile long D_8007E830;      /* _spu_RQmask */
extern long D_8007E864;      /* _spu_env */
extern volatile u_short D_800BB7B8[]; /* _spu_RQ */

/* SpuSetKey */
void func_8005C354(long on_off, u_long voice_bit)
{
    u_long hi;

    voice_bit &= 0xFFFFFF;
    hi = voice_bit >> 16;
    switch (on_off) {
    case 1:
        if (D_8007E864 & 1) {
            D_800BB7B8[0] = voice_bit;
            D_800BB7B8[1] = hi;
            D_8007E830 |= 1;
            D_8007E82C |= voice_bit;
            if (D_800BB7B8[2] & voice_bit) {
                D_800BB7B8[2] &= ~voice_bit;
            }
            if (D_800BB7B8[3] & hi) {
                D_800BB7B8[3] &= ~hi;
            }
        } else {
            D_8007E798->key_on[0] = voice_bit;
            D_8007E798->key_on[1] = hi;
            D_8007E804 |= voice_bit;
        }
        break;
    case 0:
        if (D_8007E864 & 1) {
            D_800BB7B8[2] = voice_bit;
            D_800BB7B8[3] = hi;
            D_8007E830 |= 1;
            D_8007E82C &= ~voice_bit;
            if (D_800BB7B8[0] & voice_bit) {
                D_800BB7B8[0] &= ~voice_bit;
            }
            if (D_800BB7B8[1] & hi) {
                D_800BB7B8[1] &= ~hi;
            }
        } else {
            D_8007E798->key_off[0] = voice_bit;
            D_8007E798->key_off[1] = hi;
            D_8007E804 &= ~voice_bit;
        }
        break;
    }
}
