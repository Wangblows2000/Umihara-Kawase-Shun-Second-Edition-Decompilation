/* libsnd seqinit.c: reads the header of a sequence */

#include "libsnd/libsnd_int.h"
#include "psyq/stdio.h"

/* Sets up the state of sequence seq_no and reads the header at addr: magic number,
   version, resolution, tempo, time signature. Returns 0, or -1 for a wrong
   version; the two messages are swapped in the library. */
short _SsInitSoundSeq(short seq_no, short vab_id, u_char *addr)
{
    SEQ_STRUCT *score;
    long i;
    u_char version;
    long b0, b1, b2;
    long tempo; /* microseconds per quarter note */
    u_long t;
    u_short q;

    score = _ss_score[seq_no];
    score->vab_id = vab_id;
    score->resolution = 0;
    score->rpn1 = 0;
    score->rpn2 = 0;
    score->rpn_cnt = 0;
    score->nrpn1 = 0;
    score->nrpn2 = 0;
    score->nrpn_cnt = 0;
    score->channel = 0;
    score->delta0 = 0;
    score->total_delta = 0;
    score->tempo0 = 0;
    score->tick_num0 = 0;
    score->played = 0;
    score->l_count = 1;
    score->play_mode = 0;
    score->delta_value = 0;
    score->loop_count_wait = 0;
    score->loop_count = 0;
    score->loop_active = 0;
    score->run_status = 0;
    score->channel_mute = 0;
    score->rhythm_num = 0;
    score->rhythm_den = 0;
    for (i = 0; i < 16; i++) {
        score->programs[i] = i;
        score->panpot[i] = 64;
        score->vol[i] = 127;
    }
    score->tick_wait = 1;
    score->read_pos = addr;
    /* "SEQp" as a word in one or the other byte order; only the first character counts */
    if (*score->read_pos == 'S' || *score->read_pos == 'p') {
        score->read_pos += 7;
        version = *score->read_pos++;
        if (version != 1) {
            printf("This is not SEQ Data.\n");
            return -1;
        }
    } else {
        printf("This is an old SEQ Data Format.\n");
        return 0;
    }
    b0 = *score->read_pos++;
    b1 = *score->read_pos++;
    b0 <<= 8;
    b1 |= b0;
    score->resolution = b1;
    b0 = *score->read_pos++;
    b1 = *score->read_pos++;
    b2 = *score->read_pos++;
    b0 = (b0 << 16) | (b1 << 8);
    tempo = b2 | b0;
    score->tempo0 = tempo;
    if ((long)((u_long)tempo >> 1) < 60000000 % tempo) {
        score->tempo0 = 60000000 / tempo + 1;
    } else {
        score->tempo0 = 60000000 / tempo;
    }
    score->tempo = score->tempo0;
    score->rhythm_num = *score->read_pos++;
    score->rhythm_den = *score->read_pos++;
    score->delta_value = score->delta0 = _SsReadDeltaValue(seq_no, 0);
    score->start_pos = score->read_pos;
    score->loop_pos = score->read_pos;
    score->range_end = 0;
    score->range_start = score->read_pos;
    t = score->resolution * score->tempo0;
    if (t * 10 < VBLANK_MINUS * 60) {
        score->tick_wait = (VBLANK_MINUS * 600) / t;
        score->tick_num = score->tick_wait;
    } else {
        score->tick_wait = -1;
        q = (u_long)(score->resolution * score->tempo0 * 10) / (VBLANK_MINUS * 60);
        score->tick_num = q;
        if ((u_long)(score->resolution * score->tempo0 * 10) % (VBLANK_MINUS * 60) > VBLANK_MINUS * 30) {
            score->tick_num = q + 1;
        }
    }
    score->tick_num0 = score->tick_num;
    return 0;
}
