#include "snd_int.h"

/* libspu SpuSetVoiceAttr */

extern u_short D_8007E834[]; /* _spu_voice_centerNote */
u_short func_8005CD44(short cen_hi, short cen_lo, short note_hi, short note_lo); /* _spu_note2pitch */
long func_8005BC54(long mode, u_long addr); /* _spu_FsetRXXa */

#define RAW ((volatile u_short *)D_8007E798)

#ifdef NON_MATCHING
void func_8005C744(SpuVoiceAttr *arg)
{
    volatile long i;
    volatile long j;
    long ch;
    long vNum;
    u_long mask;
    int all;
    u_short vmode;
    u_short vol;
    u_short rate;
    u_short mode;

    mask = arg->mask;
    all = (mask == 0);
    for (ch = 0; ch < 24; ch++) {
        if (!(arg->voice & (1 << ch)))
            continue;
        vNum = ch << 3;
        if (all || (mask & 0x10))
            (&D_8007E798->voice[ch])->pitch = arg->pitch;
        if (all || (mask & 0x40))
            D_8007E834[ch] = arg->sample_note;
        if (all || (mask & 0x20))
            RAW[vNum + 2] = func_8005CD44(D_8007E834[ch] >> 8, D_8007E834[ch] & 0xFF,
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
            func_8005BC54(vNum | 3, arg->addr);
        if (all || (mask & 0x10000))
            func_8005BC54(vNum | 7, arg->loop_addr);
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
            RAW[vNum + 4] = (RAW[vNum + 4] & 0xFF) | (rate << 8) | (mode << 8);
        }
        if (all || (mask & 0x1000)) {
            rate = arg->dr;
            if (rate >= 0x10)
                rate = 0xF;
            RAW[vNum + 4] = (RAW[vNum + 4] & 0xFF0F) | (rate << 4);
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
            RAW[vNum + 5] = (RAW[vNum + 5] & 0x3F) | (rate << 6) | (mode << 6);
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
            RAW[vNum + 5] = (RAW[vNum + 5] & 0xFFC0) | (rate | mode);
        }
        if (all || (mask & 0x8000)) {
            rate = arg->sl;
            if (rate >= 0x10)
                rate = 0xF;
            RAW[vNum + 4] = rate | (RAW[vNum + 4] & 0xFFF0);
        }
    }
    j = 1;
    for (i = 0; i < 2; i += 1)
        j *= 13;
}
#else
INCLUDE_RODATA("asm/nonmatchings/lib/libspu_8005C744", jtbl_8001153C);

INCLUDE_RODATA("asm/nonmatchings/lib/libspu_8005C744", jtbl_8001155C);

INCLUDE_ASM("asm/nonmatchings/lib/libspu_8005C744", func_8005C744);
#endif
