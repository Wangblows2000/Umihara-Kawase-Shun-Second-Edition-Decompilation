/* libspu spusetvoiceattr.c: SpuSetVoiceAttr */

#include "libspu/libspu_int.h"

/* Sets the attributes arg->mask (SPU_VOICE_*, 0 = all) of the voices arg->voice */
void SpuSetVoiceAttr(SpuVoiceAttr *arg)
{
    volatile long i;
    volatile long j;
    long ch;
    long vNum; /* index of the first register of the voice */
    u_long mask;
    int all;
    u_short vmode; /* bits of the register for a volume sweep, 0 = fixed volume */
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
        if (all || (mask & SPU_VOICE_PITCH))
            SPU_REG(vNum + 2) = arg->pitch;
        if (all || (mask & SPU_VOICE_SAMPLE_NOTE))
            _spu_voice_centerNote[ch] = arg->sample_note;
        if (all || (mask & SPU_VOICE_NOTE))
            SPU_REG(vNum + 2) = _spu_note2pitch(_spu_voice_centerNote[ch] >> 8, _spu_voice_centerNote[ch] & 0xFF,
                                                arg->note >> 8, arg->note & 0xFF);
        if (all || (mask & SPU_VOICE_VOLL)) {
            vmode = 0;
            vol = arg->volume.left & 0x7FFF;
            if (all || (mask & SPU_VOICE_VOLMODEL)) {
                switch (arg->volmode.left) {
                case SPU_VOICE_LINEARIncN:
                    vmode = 0x8000;
                    break;
                case SPU_VOICE_LINEARIncR:
                    vmode = 0x9000;
                    break;
                case SPU_VOICE_LINEARDecN:
                    vmode = 0xA000;
                    break;
                case SPU_VOICE_LINEARDecR:
                    vmode = 0xB000;
                    break;
                case SPU_VOICE_EXPIncN:
                    vmode = 0xC000;
                    break;
                case SPU_VOICE_EXPIncR:
                    vmode = 0xD000;
                    break;
                case SPU_VOICE_EXPDec:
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
            SPU_REG(vNum) = vol | vmode;
        }
        if (all || (mask & SPU_VOICE_VOLR)) {
            vmode = 0;
            vol = arg->volume.right & 0x7FFF;
            if (all || (mask & SPU_VOICE_VOLMODER)) {
                switch (arg->volmode.right) {
                case SPU_VOICE_LINEARIncN:
                    vmode = 0x8000;
                    break;
                case SPU_VOICE_LINEARIncR:
                    vmode = 0x9000;
                    break;
                case SPU_VOICE_LINEARDecN:
                    vmode = 0xA000;
                    break;
                case SPU_VOICE_LINEARDecR:
                    vmode = 0xB000;
                    break;
                case SPU_VOICE_EXPIncN:
                    vmode = 0xC000;
                    break;
                case SPU_VOICE_EXPIncR:
                    vmode = 0xD000;
                    break;
                case SPU_VOICE_EXPDec:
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
            SPU_REG(vNum + 1) = vol | vmode;
        }
        if (all || (mask & SPU_VOICE_WDSA))
            _spu_FsetRXXa(vNum | 3, arg->addr);
        if (all || (mask & SPU_VOICE_LSAX))
            _spu_FsetRXXa(vNum | 7, arg->loop_addr);
        if (all || (mask & SPU_VOICE_ADSR_ADSR1))
            SPU_REG(vNum + 4) = arg->adsr1;
        if (all || (mask & SPU_VOICE_ADSR_ADSR2))
            SPU_REG(vNum + 5) = arg->adsr2;
        if (all || (mask & SPU_VOICE_ADSR_AR)) {
            rate = arg->ar;
            if (rate >= 0x80)
                rate = 0x7F;
            mode = 0;
            if (all || (mask & SPU_VOICE_ADSR_AMODE)) {
                if (arg->a_mode == SPU_VOICE_EXPIncN)
                    mode = 0x80;
            }
            adsr = SPU_REG(vNum + 4);
            SPU_REG(vNum + 4) = (adsr & 0xFF) | ((rate | mode) << 8);
        }
        if (all || (mask & SPU_VOICE_ADSR_DR)) {
            rate = arg->dr;
            if (rate >= 0x10)
                rate = 0xF;
            adsr = SPU_REG(vNum + 4);
            SPU_REG(vNum + 4) = (adsr & 0xFF0F) | (rate << 4);
        }
        if (all || (mask & SPU_VOICE_ADSR_SR)) {
            rate = arg->sr;
            if (rate >= 0x80)
                rate = 0x7F;
            mode = 0x100;
            if (all || (mask & SPU_VOICE_ADSR_SMODE)) {
                switch (arg->s_mode) {
                case SPU_VOICE_LINEARIncN:
                    mode = 0;
                    break;
                case SPU_VOICE_EXPIncN:
                    mode = 0x200;
                    break;
                case SPU_VOICE_EXPDec:
                    mode = 0x300;
                    break;
                }
            }
            adsr = SPU_REG(vNum + 5);
            SPU_REG(vNum + 5) = (adsr & 0x3F) | ((rate | mode) << 6);
        }
        if (all || (mask & SPU_VOICE_ADSR_RR)) {
            rate = arg->rr;
            if (rate >= 0x20)
                rate = 0x1F;
            mode = 0;
            if (all || (mask & SPU_VOICE_ADSR_RMODE)) {
                switch (arg->r_mode) {
                case SPU_VOICE_LINEARDecN:
                    mode = 0;
                    break;
                case SPU_VOICE_EXPDec:
                    mode = 0x20;
                    break;
                }
            }
            adsr = SPU_REG(vNum + 5);
            SPU_REG(vNum + 5) = (adsr & 0xFFC0) | (rate | mode);
        }
        if (all || (mask & SPU_VOICE_ADSR_SL)) {
            rate = arg->sl;
            if (rate >= 0x10)
                rate = 0xF;
            adsr = SPU_REG(vNum + 4);
            SPU_REG(vNum + 4) = (adsr & 0xFFF0) | rate;
        }
    }
    /* waits a moment */
    j = 1;
    for (i = 0; i < 2; i += 1)
        j *= 13;
}
