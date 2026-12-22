#include "libsnd/libsnd_int.h"

/* libspu SpuSetVoiceAttr */

extern u_short _spu_voice_centerNote[]; /* _spu_voice_centerNote */
u_short _spu_note2pitch(short cen_hi, short cen_lo, short note_hi, short note_lo); /* _spu_note2pitch */
long _spu_FsetRXXa(long mode, u_long addr); /* _spu_FsetRXXa */

#define RAW ((volatile u_short *)_spu_RXX)

void SpuSetVoiceAttr(SpuVoiceAttr *arg)
{
    volatile long i;
    volatile long j;
    long ch;
    long vNum;
    u_long mask;
    int all;
    u_short vmode;
    u_short vol;
    u_long rate;
    u_long mode;
    u_short adsr;

    mask = arg->mask;
    all = (mask == 0);
    for (ch = 0; ch < 24; ch++) {
        if (!(arg->voice & (1 << ch)))
            continue;
        vNum = ch << 3;
        if (all || (mask & 0x10))
            RAW[vNum + 2] = arg->pitch;
        if (all || (mask & 0x40))
            _spu_voice_centerNote[ch] = arg->sample_note;
        if (all || (mask & 0x20))
            RAW[vNum + 2] = _spu_note2pitch(_spu_voice_centerNote[ch] >> 8, _spu_voice_centerNote[ch] & 0xFF,
                                          arg->note >> 8, arg->note & 0xFF);
        if (all || (mask & 1)) {
            vmode = 0;
            vol = arg->volume.left & 0x7FFF;
            if (all || (mask & 4)) {
                switch (arg->volmode.left) {
                case 1:
                    vmode = 0x8000;
                    break;
                case 2:
                    vmode = 0x9000;
                    break;
                case 3:
                    vmode = 0xA000;
                    break;
                case 4:
                    vmode = 0xB000;
                    break;
                case 5:
                    vmode = 0xC000;
                    break;
                case 6:
                    vmode = 0xD000;
                    break;
                case 7:
                    vmode = 0xE000;
                    break;
                }
            }
            if (vmode) {
                if (arg->volume.left >= 0x80)
                    vol = 0x7F;
                else if (arg->volume.left < 0)
                    vol = 0;
            }
            RAW[vNum] = vol | vmode;
        }
        if (all || (mask & 2)) {
            vmode = 0;
            vol = arg->volume.right & 0x7FFF;
            if (all || (mask & 8)) {
                switch (arg->volmode.right) {
                case 1:
                    vmode = 0x8000;
                    break;
                case 2:
                    vmode = 0x9000;
                    break;
                case 3:
                    vmode = 0xA000;
                    break;
                case 4:
                    vmode = 0xB000;
                    break;
                case 5:
                    vmode = 0xC000;
                    break;
                case 6:
                    vmode = 0xD000;
                    break;
                case 7:
                    vmode = 0xE000;
                    break;
                }
            }
            if (vmode) {
                if (arg->volume.right >= 0x80)
                    vol = 0x7F;
                else if (arg->volume.right < 0)
                    vol = 0;
            }
            RAW[vNum + 1] = vol | vmode;
        }
        if (all || (mask & 0x80))
            _spu_FsetRXXa(vNum | 3, arg->addr);
        if (all || (mask & 0x10000))
            _spu_FsetRXXa(vNum | 7, arg->loop_addr);
        if (all || (mask & 0x20000))
            RAW[vNum + 4] = arg->adsr1;
        if (all || (mask & 0x40000))
            RAW[vNum + 5] = arg->adsr2;
        if (all || (mask & 0x800)) {
            rate = arg->ar;
            if (rate >= 0x80)
                rate = 0x7F;
            mode = 0;
            if (all || (mask & 0x100)) {
                if (arg->a_mode == 5)
                    mode = 0x80;
            }
            adsr = RAW[vNum + 4];
            RAW[vNum + 4] = (adsr & 0xFF) | ((rate | mode) << 8);
        }
        if (all || (mask & 0x1000)) {
            rate = arg->dr;
            if (rate >= 0x10)
                rate = 0xF;
            adsr = RAW[vNum + 4];
            RAW[vNum + 4] = (adsr & 0xFF0F) | (rate << 4);
        }
        if (all || (mask & 0x2000)) {
            rate = arg->sr;
            if (rate >= 0x80)
                rate = 0x7F;
            mode = 0x100;
            if (all || (mask & 0x200)) {
                switch (arg->s_mode) {
                case 1:
                    mode = 0;
                    break;
                case 5:
                    mode = 0x200;
                    break;
                case 7:
                    mode = 0x300;
                    break;
                }
            }
            adsr = RAW[vNum + 5];
            RAW[vNum + 5] = (adsr & 0x3F) | ((rate | mode) << 6);
        }
        if (all || (mask & 0x4000)) {
            rate = arg->rr;
            if (rate >= 0x20)
                rate = 0x1F;
            mode = 0;
            if (all || (mask & 0x400)) {
                switch (arg->r_mode) {
                case 3:
                    mode = 0;
                    break;
                case 7:
                    mode = 0x20;
                    break;
                }
            }
            adsr = RAW[vNum + 5];
            RAW[vNum + 5] = (adsr & 0xFFC0) | (rate | mode);
        }
        if (all || (mask & 0x8000)) {
            rate = arg->sl;
            if (rate >= 0x10)
                rate = 0xF;
            adsr = RAW[vNum + 4];
            RAW[vNum + 4] = (adsr & 0xFFF0) | rate;
        }
    }
    j = 1;
    for (i = 0; i < 2; i += 1)
        j *= 13;
}
