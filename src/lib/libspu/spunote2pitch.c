/* libspu spunote2pitch.c: conversion between note and pitch; then SsSeqCalledTbyT of libsnd */

#include "libsnd/libsnd_int.h"

extern u_short _spu_note_table[]; /* pitch of the 12 notes of an octave */
extern u_short _spu_fine_table[]; /* factor for 1/128 of a note, 0x10000 = 1 */

void _SsSndCrescendo(short sep_no, short seq_no);

/* Pitch of the note note_hi + note_lo / 128 for a waveform with the note cen_hi */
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

/* The reverse: returns the note in the high byte, 1/128 in the low byte. Not used in this program. */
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

/* The tick: updates the voices, then plays, pauses, resumes or stops each sequence that is open */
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
                if (_ss_score[i][j].flags & SEQ_PLAY) {
                    _SsSndPlay(i, j);
                    if (_ss_score[i][j].flags & SEQ_CRESCENDO) {
                        _SsSndCrescendo(i, j);
                    }
                    if (_ss_score[i][j].flags & SEQ_DECRESCENDO) {
                        _SsSndCrescendo(i, j);
                    }
                    if (_ss_score[i][j].flags & SEQ_ACCELERANDO) {
                        _SsSndTempo(i, j);
                    }
                    if (_ss_score[i][j].flags & SEQ_RITARDANDO) {
                        _SsSndTempo(i, j);
                    }
                }
                if (_ss_score[i][j].flags & SEQ_PAUSE) {
                    _SsSndPause(i, j);
                }
                if (_ss_score[i][j].flags & SEQ_REPLAY) {
                    _SsSndReplay(i, j);
                }
                if (_ss_score[i][j].flags & SEQ_STOP) {
                    _SsSndStop(i, j);
                    _ss_score[i][j].flags = 0;
                }
            }
        }
    }
    _snd_ev_flag = 0;
}

/* Tick of a volume change: moves the volume towards voll + fade_vol.
   SEQ_DECRESCENDO is never cleared here. */
void _SsSndCrescendo(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];
    short voll, volr;
    long d, l, r;

    score->fade_tick++;
    if (score->fade_time < score->fade_tick) {
        _ss_score[sep_no][seq_no].flags &= ~SEQ_CRESCENDO;
    } else {
        d = score->fade_vol * score->fade_tick / score->fade_time;
        d -= score->fade_done;
        if (d != 0) {
            score->fade_done += d;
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
                _ss_score[sep_no][seq_no].flags &= ~SEQ_CRESCENDO;
            }
        }
    }
    _SsVmGetSeqVol(sep_no | (seq_no << 8), &score->cur_voll, &score->cur_volr);
}
