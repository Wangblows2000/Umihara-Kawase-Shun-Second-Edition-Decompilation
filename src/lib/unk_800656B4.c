#include "snd_int.h"

extern char D_800BC934; /* spuVmMaxVoice */
extern short D_800BC670[]; /* _svm_sreg_buf, 8 shorts per voice */
extern u_char D_800BC650[]; /* _svm_sreg_dirty */
long func_80066884(short vab_id, short prog);
u_short func_80064990();

#ifdef NON_MATCHING
/* _SsVmPBVoice */
short func_800656B4(short voice, short seq_sep_no, short vab_id, short prog, u_short pitch)
{
    short pb;
    u_short note;
    u_short fine;
    u_short tn;
    int t;

    pb = pitch - 64;
    if (D_800BC110[voice].seq_sep_no != seq_sep_no || D_800BC110[voice].vab_id != vab_id || D_800BC110[voice].pg != prog) {
        return 0;
    }
    note = D_800BC110[voice].note;
    tn = (u_short)D_800BC110[voice].tone + D_800BC940.prog * 16;
    if (pb > 0) {
        t = pb * D_800BC930[tn].pbmax;
        note += t / 63;
        fine = (t % 63) * 2;
    } else if (pb < 0) {
        t = pb * D_800BC930[tn].pbmin;
        note = note + t / 64 - 1;
        fine = (t % 64) * 2 + 127;
    } else {
        fine = 0;
    }
    D_800BC940.tone = D_800BC110[voice].tone;
    D_800BC940.voice = voice;
    D_800BC670[voice * 8 + 2] = func_80064990(note, fine);
    D_800BC650[voice] |= 4;
    return 1;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/unk_800656B4", func_800656B4);
#endif

short func_800656B4(short voice, short seq_sep_no, short vab_id, short prog, u_short pitch);

/* _SsVmPitchBend */
long func_800658A0(int seq_sep_no, short vab_id, short prog, u_short pitch)
{
    long ret = 0;
    short i;

    func_80066884(vab_id, prog);
    D_800BC940.seq_sep_no = seq_sep_no;
    for (i = 0; i < D_800BC934; i++) {
        ret += func_800656B4(i, seq_sep_no, vab_id, prog, pitch);
    }
    return ret;
}
