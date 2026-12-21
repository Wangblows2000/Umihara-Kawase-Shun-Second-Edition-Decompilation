#include "snd_int.h"

typedef struct {
    u_char tones;
    u_char mvol;
    u_char prior;
    u_char mode;
    u_char mpan;
    u_char reserved0;
    short attr;
    u_long reserved1;
    u_long reserved2;
} ProgAtr;

extern ProgAtr *D_800BC924; /* _svm_pg */
long func_80066884(short vab_id, short prog);

short func_80065984(short vab_id, short prog, u_char mvol)
{
    if (func_80066884(vab_id, prog) != 0) {
        return -1;
    }
    D_800BC924[prog].mvol = mvol;
    return D_800BC924[prog].mvol;
}

long func_80066884(short vab_id, short prog);

short func_800659F4(short vab_id, short prog)
{
    if (func_80066884(vab_id, prog) != 0) {
        return -1;
    }
    return D_800BC924[prog].mvol;
}

short func_80065A44(short vab_id, short prog, u_char mpan)
{
    if (func_80066884(vab_id, prog) != 0) {
        return -1;
    }
    D_800BC924[prog].mpan = mpan;
    return D_800BC924[prog].mpan;
}

short func_80065AB4(short vab_id, short prog)
{
    if (func_80066884(vab_id, prog) != 0) {
        return -1;
    }
    return D_800BC924[prog].mpan;
}

#ifdef NON_MATCHING
extern char D_800BC934;             /* spuVmMaxVoice */
extern unsigned int D_8007E9D8;     /* _snd_vmask */
extern u_char *D_800BC92C;          /* _svm_vh */
extern short D_800BC920;            /* _svm_stereo_mono */
extern short D_800BC670[]; /* _svm_sreg_buf, 8 shorts per voice */
extern u_char D_800BC650[];         /* _svm_sreg_dirty */

/* _SsVmSetSeqVol */
short func_80065B04(short seq_sep_no, short voll, short volr)
{
    SEQ_STRUCT *score;
    short i;
    int vol;
    u_int uvol, tl, tr;
    u_short l, r;
    u_char pan;

    score = D_800BB870[seq_sep_no & 0xFF] + ((seq_sep_no & 0xFF00) >> 8);
    score->voll = voll;
    score->volr = volr;
    if ((u_short)score->voll >= 0x7F) {
        score->voll = 0x7F;
    }
    if ((u_short)score->volr >= 0x7F) {
        score->volr = 0x7F;
    }
    for (i = 0; i < D_800BC934; i++) {
        if (!(D_8007E9D8 & (1 << i)) && D_800BC110[i].seq_sep_no == seq_sep_no && D_800BC110[i].vab_id == score->vab_id) {
            func_80066884(D_800BC110[i].vab_id, D_800BC110[i].prog);
            vol = D_800BC110[i].vol * (short)score->vol[D_800BC110[i].channel] / 127 * 0x3FFF;
            vol = vol * D_800BC92C[0x18] / 16129;
            uvol = (u_int)(vol * D_800BC924[D_800BC110[i].pg].mvol * D_800BC930[D_800BC110[i].prog * 16 + D_800BC110[i].tone].vol) / 16129;
            tl = uvol * (u_short)score->voll / 127;
            tr = uvol * (u_short)score->volr / 127;
            pan = D_800BC930[D_800BC110[i].prog * 16 + D_800BC110[i].tone].pan;
            if (pan < 64) {
                l = tl;
                r = tr * pan / 63;
            } else {
                l = tl * (127 - pan) / 63;
                r = tr;
            }
            pan = D_800BC924[D_800BC110[i].pg].mpan;
            if (pan < 64) {
                r = r * pan / 63;
            } else {
                l = l * (127 - pan) / 63;
            }
            pan = D_800BC110[i].pan;
            if (pan < 64) {
                r = r * pan / 63;
            } else {
                l = l * (127 - pan) / 63;
            }
            if (D_800BC920 == 1) {
                if (l < r) {
                    l = r;
                } else {
                    r = l;
                }
            }
            l = l * l / 0x3FFF;
            r = r * r / 0x3FFF;
            D_800BC670[i * 8] = l;
            D_800BC670[i * 8 + 1] = r;
            D_800BC650[i] |= 3;
        }
    }
    return seq_sep_no;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/unk_80065984", func_80065B04);
#endif

/* _SsVmGetSeqVol */
short func_80066070(short seq_sep_no, short *voll, short *volr)
{
    SEQ_STRUCT *score = D_800BB870[seq_sep_no & 0xFF];

    D_800BC940.seq_sep_no = seq_sep_no;
    score += (seq_sep_no & 0xFF00) >> 8;
    *voll = score->voll;
    *volr = score->volr;
    return D_800BC940.seq_sep_no;
}

/* _SsVmGetSeqLVol */
short func_800660D4(short seq_sep_no)
{
    SEQ_STRUCT *score = D_800BB870[seq_sep_no & 0xFF];

    D_800BC940.seq_sep_no = seq_sep_no;
    score += (seq_sep_no & 0xFF00) >> 8;
    return score->voll;
}

/* _SsVmGetSeqRVol */
short func_8006611C(short seq_sep_no)
{
    SEQ_STRUCT *score = D_800BB870[seq_sep_no & 0xFF];

    D_800BC940.seq_sep_no = seq_sep_no;
    score += (seq_sep_no & 0xFF00) >> 8;
    return score->volr;
}

extern char D_800BC934;             /* spuVmMaxVoice */
extern unsigned int D_8007E9D8;     /* _snd_vmask */
void func_80065124(int);

/* _SsVmSeqKeyOff */
void func_80066164(short seq_sep_no)
{
    u_char i;

    for (i = 0; i < D_800BC934; i++) {
        if (!(D_8007E9D8 & (1 << i)) && D_800BC110[i].seq_sep_no == seq_sep_no) {
            D_800BC940.voice = i;
            func_80065124(0);
        }
    }
}

/* _SsVmSelectToneAndVag; the original reads only the low byte of vag (lbu) */
u_char func_80066214(u_char *vag_nums, u_char *tone_nums)
{
    char i;
    u_char count = 0;

    for (i = 0; i < D_800BC940.unk0; i++) {
        if (D_800BC930[D_800BC940.prog * 16 + i].min <= D_800BC940.unk2 && D_800BC940.unk2 <= D_800BC930[D_800BC940.prog * 16 + i].max) {
            tone_nums[count] = *(u_char *)&D_800BC930[D_800BC940.prog * 16 + i].vag;
            vag_nums[count++] = i;
        }
    }
    return count;
}
