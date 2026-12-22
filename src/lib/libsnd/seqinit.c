#include "libsnd/libsnd_int.h"

/* _SsInitSoundSeq */
extern long VBLANK_MINUS;   /* VSync rate (_snd_seq_tick_env) */
extern char str_not_SEQ_data[]; /* version error */
extern char str_old_SEQ_format[]; /* "This is not SEQ Data." */
int printf(char *fmt, ...); /* printf */

short _SsInitSoundSeq(short seq_no, short vab_id, u_char *addr)
{
    SEQ_STRUCT *score;
    long i;
    u_char version;
    long b0, b1, b2;
    long tempo;
    u_long t;
    u_short q;

    score = _ss_score[seq_no];
    score->vab_id = vab_id;
    score->unk50 = 0;
    score->unk18 = 0;
    score->unk19 = 0;
    score->unk1E = 0;
    score->unk1A = 0;
    score->unk1B = 0;
    score->unk1F = 0;
    score->channel = 0;
    score->unk84 = 0;
    score->unk88 = 0;
    score->unk8C = 0;
    score->unk56 = 0;
    score->unk21 = 0;
    score->unk20 = 1;
    score->unk14 = 0;
    score->delta_value = 0;
    score->unk1C = 0;
    score->unk1D = 0;
    score->unk15 = 0;
    score->unk16 = 0;
    score->channel_mute = 0;
    score->unk24 = 0;
    score->unk25 = 0;
    for (i = 0; i < 16; i++) {
        score->programs[i] = i;
        score->panpot[i] = 64;
        score->vol[i] = 127;
    }
    score->unk52 = 1;
    score->read_pos = addr;
    if (*score->read_pos == 'S' || *score->read_pos == 'p') {
        score->read_pos += 7;
        version = *score->read_pos++;
        if (version != 1) {
            printf(str_not_SEQ_data);
            return -1;
        }
    } else {
        printf(str_old_SEQ_format);
        return 0;
    }
    b0 = *score->read_pos++;
    b1 = *score->read_pos++;
    b0 <<= 8;
    b1 |= b0;
    score->unk50 = b1;
    b0 = *score->read_pos++;
    b1 = *score->read_pos++;
    b2 = *score->read_pos++;
    b0 = (b0 << 16) | (b1 << 8);
    tempo = b2 | b0;
    score->unk8C = tempo;
    if ((long)((u_long)tempo >> 1) < 60000000 % tempo) {
        score->unk8C = 60000000 / tempo + 1;
    } else {
        score->unk8C = 60000000 / tempo;
    }
    score->unk94 = score->unk8C;
    score->unk24 = *score->read_pos++;
    score->unk25 = *score->read_pos++;
    score->delta_value = score->unk84 = _SsReadDeltaValue(seq_no, 0);
    score->loop_pos = score->read_pos;
    score->unk08 = score->read_pos;
    score->unk10 = 0;
    score->unk0C = score->read_pos;
    t = score->unk50 * score->unk8C;
    if (t * 10 < VBLANK_MINUS * 60) {
        score->unk52 = (VBLANK_MINUS * 600) / t;
        score->unk54 = score->unk52;
    } else {
        score->unk52 = -1;
        q = (u_long)(score->unk50 * score->unk8C * 10) / (VBLANK_MINUS * 60);
        score->unk54 = q;
        if ((u_long)(score->unk50 * score->unk8C * 10) % (VBLANK_MINUS * 60) > VBLANK_MINUS * 30) {
            score->unk54 = q + 1;
        }
    }
    score->unk56 = score->unk54;
    return 0;
}

INCLUDE_RODATA("asm/nonmatchings/lib/libsnd/seqinit", str_not_SEQ_data);

INCLUDE_RODATA("asm/nonmatchings/lib/libsnd/seqinit", str_old_SEQ_format);
