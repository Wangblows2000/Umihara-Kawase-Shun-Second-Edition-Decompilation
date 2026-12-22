#include "snd_int.h"

extern u_short D_8007E888[]; /* _spu_ntable */
extern u_short D_8007E8A0[]; /* _spu_ftable */

/* _spu_note2pitch: the table lookup in place (`idx = D_8007E888[idx]`) gives
   idx the refs that put it ahead of q = ns / 12 in global-alloc (gccdbg g) */
u_short _spu_note2pitch(short cen_hi, short cen_lo, short note_hi, short note_lo)
{
    short ns, idx, octave;
    u_short fine;
    u_long pitch;

    fine = note_lo + cen_lo;
    ns = note_hi + (fine >> 7) - cen_hi;
    octave = ns / 12 - 2;
    fine %= 128;
    idx = ns % 12;
    if (idx < 0) {
        idx += 12;
        octave = ns / 12 - 3;
    }
    idx = D_8007E888[idx];
    pitch = ((u_short)idx * D_8007E8A0[fine]) >> 16;
    if (octave >= 0) {
        pitch = 0x3FFF;
    } else {
        pitch += 1 << (-octave - 1);
        pitch >>= -octave;
    }
    return pitch;
}

/* _spu_pitch2note: `/ 128` and `% 128` share one zero
   extension of f; `(u_short)f & 0x7E` is narrowed by the front end and masks f
   itself. `fine + 1 + f` gives fine + (f + 1), `f++` keeps f in one register */
long _spu_pitch2note(short note, long fine, u_short pitch)
{
    long i;
    long bit = 0;
    u_short n;
    long f;
    u_short q;

    if (pitch >= 0x4000) {
        pitch = 0x3FFF;
    }
    for (i = 0; i < 14; i++) {
        if ((pitch >> i) & 1) {
            bit = i;
        }
    }
    pitch = pitch << (15 - bit);
    for (i = 11; i >= 0; i--) {
        if (pitch >= D_8007E888[i]) {
            n = i;
            break;
        }
    }
    q = ((u_long)pitch << 15) / D_8007E888[n];
    for (i = 127; i >= 0; i--) {
        if (q >= D_8007E8A0[i]) {
            f = i;
            break;
        }
    }
    f = fine + 1 + f;
    n = n + (note + (bit - 12) * 12) + (u_short)f / 128;
    f = (u_short)f % 128;
    return (n << 8) | (f & ~1);
}

/* SsSeqCalledTbyT */
extern long D_800BB864;  /* _snd_ev_flag */
extern long D_800BB868;  /* _snd_openflag */
extern short D_800BC0F0; /* _snd_seq_s_max */
extern short D_800BC0F2; /* _snd_seq_t_max */
void func_800630C4(void);                    /* _SsVmFlush */
void func_8005D464(short sep_no, short seq_no); /* _SsSndPlay */
void func_8005D1B4(short sep_no, short seq_no); /* _SsSndCrescendo */
void func_80061C74(short sep_no, short seq_no); /* _SsSndTempo */
void func_8005D3C4(short sep_no, short seq_no); /* _SsSndPause */
void func_8005DD34(short sep_no, short seq_no); /* _SsSndReplay */
void func_80061454(short sep_no, short seq_no); /* _SsSndStop */

void SsSeqCalledTbyT(void)
{
    int i, j;

    if (D_800BB864 == 1) {
        return;
    }
    D_800BB864 = 1;
    func_800630C4();
    for (i = 0; i < D_800BC0F0; i++) {
        if (D_800BB868 & (1 << i)) {
            for (j = 0; j < D_800BC0F2; j++) {
                if (D_800BB870[i][j].flags & 1) {
                    func_8005D464(i, j);
                    if (D_800BB870[i][j].flags & 0x10) {
                        func_8005D1B4(i, j);
                    }
                    if (D_800BB870[i][j].flags & 0x20) {
                        func_8005D1B4(i, j);
                    }
                    if (D_800BB870[i][j].flags & 0x40) {
                        func_80061C74(i, j);
                    }
                    if (D_800BB870[i][j].flags & 0x80) {
                        func_80061C74(i, j);
                    }
                }
                if (D_800BB870[i][j].flags & 2) {
                    func_8005D3C4(i, j);
                }
                if (D_800BB870[i][j].flags & 8) {
                    func_8005DD34(i, j);
                }
                if (D_800BB870[i][j].flags & 4) {
                    func_80061454(i, j);
                    D_800BB870[i][j].flags = 0;
                }
            }
        }
    }
    D_800BB864 = 0;
}

/* volume fade step (flags 0x10/0x20) */
void func_80065B04(short seq_sep_no, u_short voll, u_short volr, short flag); /* _SsVmSetSeqVol */
void _SsVmGetSeqVol(short seq_sep_no, short *voll, short *volr); /* _SsVmGetSeqVol */

void func_8005D1B4(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &D_800BB870[sep_no][seq_no];
    short voll, volr;
    long d, l, r;

    score->unkA0++;
    if (score->unk9C < score->unkA0) {
        D_800BB870[sep_no][seq_no].flags &= ~0x10;
    } else {
        d = score->unk48 * score->unkA0 / score->unk9C;
        d -= score->unk4A;
        if (d != 0) {
            score->unk4A += d;
            _SsVmGetSeqVol(sep_no | (seq_no << 8), &voll, &volr);
            l = (u_short)voll + d;
            if (l >= 0x80) {
                l = 0x7F;
            }
            if (l < 0) {
                l = 0;
            }
            r = (u_short)volr + d;
            if (r >= 0x80) {
                r = 0x7F;
            }
            if (r < 0) {
                r = 0;
            }
            func_80065B04(sep_no | (seq_no << 8), l, r, 1);
            if ((l == 0x7F && r == l) || (l == 0 && r == 0)) {
                D_800BB870[sep_no][seq_no].flags &= ~0x10;
            }
        }
    }
    _SsVmGetSeqVol(sep_no | (seq_no << 8), &score->unk5C, &score->unk5E);
}
