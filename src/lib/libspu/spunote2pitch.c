#include "libsnd/libsnd_int.h"

extern u_short _spu_note_table[]; /* _spu_ntable */
extern u_short _spu_fine_table[]; /* _spu_ftable */

/* _spu_note2pitch: the table lookup in place (`idx = _spu_note_table[idx]`) gives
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
    idx = _spu_note_table[idx];
    pitch = ((u_short)idx * _spu_fine_table[fine]) >> 16;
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
        if (pitch >= _spu_note_table[i]) {
            n = i;
            break;
        }
    }
    q = ((u_long)pitch << 15) / _spu_note_table[n];
    for (i = 127; i >= 0; i--) {
        if (q >= _spu_fine_table[i]) {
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
extern long _snd_ev_flag;  /* _snd_ev_flag */
extern long _snd_openflag;  /* _snd_openflag */
extern short _snd_seq_s_max; /* _snd_seq_s_max */
extern short _snd_seq_t_max; /* _snd_seq_t_max */
void _SsVmFlush(void);                    /* _SsVmFlush */
void _SsSndPlay(short sep_no, short seq_no); /* _SsSndPlay */
void _SsSndCrescendo(short sep_no, short seq_no); /* _SsSndCrescendo */
void _SsSndTempo(short sep_no, short seq_no); /* _SsSndTempo */
void _SsSndPause(short sep_no, short seq_no); /* _SsSndPause */
void _SsSndReplay(short sep_no, short seq_no); /* _SsSndReplay */
void _SsSndStop(short sep_no, short seq_no); /* _SsSndStop */

void SsSeqCalledTbyT(void)
{
    int i, j;

    if (_snd_ev_flag == 1) {
        return;
    }
    _snd_ev_flag = 1;
    _SsVmFlush();
    for (i = 0; i < _snd_seq_s_max; i++) {
        if (_snd_openflag & (1 << i)) {
            for (j = 0; j < _snd_seq_t_max; j++) {
                if (_ss_score[i][j].flags & 1) {
                    _SsSndPlay(i, j);
                    if (_ss_score[i][j].flags & 0x10) {
                        _SsSndCrescendo(i, j);
                    }
                    if (_ss_score[i][j].flags & 0x20) {
                        _SsSndCrescendo(i, j);
                    }
                    if (_ss_score[i][j].flags & 0x40) {
                        _SsSndTempo(i, j);
                    }
                    if (_ss_score[i][j].flags & 0x80) {
                        _SsSndTempo(i, j);
                    }
                }
                if (_ss_score[i][j].flags & 2) {
                    _SsSndPause(i, j);
                }
                if (_ss_score[i][j].flags & 8) {
                    _SsSndReplay(i, j);
                }
                if (_ss_score[i][j].flags & 4) {
                    _SsSndStop(i, j);
                    _ss_score[i][j].flags = 0;
                }
            }
        }
    }
    _snd_ev_flag = 0;
}

/* volume fade step (flags 0x10/0x20) */
void _SsVmSetSeqVol(short seq_sep_no, u_short voll, u_short volr, short flag); /* _SsVmSetSeqVol */
void _SsVmGetSeqVol(short seq_sep_no, short *voll, short *volr); /* _SsVmGetSeqVol */

void _SsSndCrescendo(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    short voll, volr;
    long d, l, r;

    score->unkA0++;
    if (score->unk9C < score->unkA0) {
        _ss_score[sep_no][seq_no].flags &= ~0x10;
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
            _SsVmSetSeqVol(sep_no | (seq_no << 8), l, r, 1);
            if ((l == 0x7F && r == l) || (l == 0 && r == 0)) {
                _ss_score[sep_no][seq_no].flags &= ~0x10;
            }
        }
    }
    _SsVmGetSeqVol(sep_no | (seq_no << 8), &score->unk5C, &score->unk5E);
}
