/* libsnd sndtempo.c: tick of a tempo change */

#include "libsnd/libsnd_int.h"

/* Moves the tempo towards tempo_goal and computes the ticks. Nothing in this
   program starts a tempo change. */
void _SsSndTempo(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = &_ss_score[sep_no][seq_no];

    score->tempo_time--;
    if (score->tempo_time < 0) {
        _ss_score[sep_no][seq_no].flags &= ~SEQ_ACCELERANDO;
        _ss_score[sep_no][seq_no].flags &= ~SEQ_RITARDANDO;
        return;
    }
    if (score->tempo_step > 0) {
        if (score->tempo_time % score->tempo_step != 0) {
            return;
        }
        {
            u_long t;
            if ((u_long)score->tempo > (u_long)score->tempo_goal) {
                t = score->tempo - 1;
            } else if ((u_long)score->tempo < (u_long)score->tempo_goal) {
                t = score->tempo + 1;
            } else {
                goto calc;
            }
            score->tempo = t;
        }
    } else {
        if ((u_long)score->tempo > (u_long)score->tempo_goal) {
            score->tempo += score->tempo_step;
            if ((u_long)score->tempo < (u_long)score->tempo_goal) {
                score->tempo = score->tempo_goal;
            }
        } else if ((u_long)score->tempo < (u_long)score->tempo_goal) {
            score->tempo -= score->tempo_step;
            if ((u_long)score->tempo > (u_long)score->tempo_goal) {
                score->tempo = score->tempo_goal;
            }
        }
    }
calc:
    score->tick_num = (u_long)(score->resolution * score->tempo * 10) / (VBLANK_MINUS * 60);
    if (score->tick_num <= 0) {
        score->tick_num = 1;
    }
    if (score->tempo_time == 0 || score->tempo == score->tempo_goal) {
        _ss_score[sep_no][seq_no].flags &= ~SEQ_ACCELERANDO;
        _ss_score[sep_no][seq_no].flags &= ~SEQ_RITARDANDO;
    }
}
