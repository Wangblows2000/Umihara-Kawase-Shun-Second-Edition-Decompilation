/* libsnd midiread.c: reads the events of a sequence */

#include "libsnd/libsnd_int.h"

long _SsGetSeqData(short sep_no, short seq_no);

/* One tick: runs all events that are due */
void _SsSeqPlay(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = _ss_score[sep_no] + seq_no;
    long t;

    if (score->delta_value - score->tick_num > 0) {
        if (score->tick_wait > 0) {
            score->tick_wait--;
        } else if (score->tick_wait == 0) {
            score->tick_wait = score->tick_num;
            score->delta_value--;
        } else {
            score->delta_value -= score->tick_num;
        }
    } else if (score->tick_num >= score->delta_value) {
        t = score->delta_value;
        do {
            do {
                _SsGetSeqData(sep_no, seq_no);
            } while (score->delta_value == 0);
            t += score->delta_value;
        } while (t < score->tick_num);
        score->delta_value = t - score->tick_num;
    }
}

/* End of a sequence: repeats it, or stops it and starts the next one */
void _SsSeqGetEof(short sep_no, short seq_no, u_char data)
{
    SEQ_STRUCT *score = _ss_score[sep_no] + seq_no;

    score->played++;
    if (score->l_count == 0) {
        score->total_delta = 0;
        score->loop_count_wait = 0;
        score->delta_value = 0;
        if (_ss_score[sep_no][seq_no].flags & SEQ_RANGE) {
            score->read_pos = score->range_start;
        } else {
            score->read_pos = score->start_pos;
        }
    } else if (score->played < score->l_count) {
        score->total_delta = 0;
        score->loop_count_wait = 0;
        score->delta_value = 0;
        if (_ss_score[sep_no][seq_no].flags & SEQ_RANGE) {
            score->read_pos = score->range_start;
            score->loop_pos = score->range_start;
        } else {
            score->read_pos = score->start_pos;
            score->loop_pos = score->start_pos;
        }
    } else {
        _ss_score[sep_no][seq_no].flags &= ~SEQ_PLAY;
        _ss_score[sep_no][seq_no].flags &= ~SEQ_REPLAY;
        _ss_score[sep_no][seq_no].flags &= ~SEQ_PAUSE;
        _ss_score[sep_no][seq_no].flags |= SEQ_FINISHED;
        _ss_score[sep_no][seq_no].flags |= SEQ_STOP;
        score->play_mode = 0;
        if (_ss_score[sep_no][seq_no].flags & SEQ_RANGE) {
            score->loop_pos = score->range_start;
        } else {
            score->loop_pos = score->start_pos;
        }
        if (score->next_sep != -1) {
            score->play_mode = 0;
            _SsSndNextSep(score->next_sep, score->next_seq);
            _SsVmSeqKeyOff(sep_no | (seq_no << 8));
        }
        _SsVmSeqKeyOff(sep_no | (seq_no << 8));
        score->delta_value = score->tick_num;
    }
}

/* Reads one event and calls its function in _SsFCALL. Returns 1 at the end of the
   track, -1 at the end of a range, else 0. */
long _SsGetSeqData(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = _ss_score[sep_no] + seq_no;
    u_char c;    /* status byte, or first data byte under running status */
    u_char vel;
    u_char note;
    u_char data; /* control / program number or meta event type */
    long st;
    long ret = 0;

    c = *score->read_pos++;
    if ((_ss_score[sep_no][seq_no].flags & (SEQ_RANGE | SEQ_PLAY)) == (SEQ_RANGE | SEQ_PLAY)
        && score->read_pos == (u_char *)score->range_end + 1) {
        _SsSeqGetEof(sep_no, seq_no, ((u_char *)score->range_end)[1]);
        return -1;
    }
    if (c & 0x80) {
        score->channel = c & 0xF;
        st = c & 0xF0;
        switch (st) {
        case MIDI_NOTE_ON:
            score->run_status = st;
            note = *score->read_pos++;
            vel = *score->read_pos++;
            score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
            _SsFCALL.noteon(sep_no, seq_no, note, vel);
            break;
        case MIDI_CONTROL:
            score->run_status = st;
            data = *score->read_pos++;
            _SsFCALL.control[0](sep_no, seq_no, data);
            break;
        case MIDI_PROGRAM:
            score->run_status = st;
            data = *score->read_pos++;
            _SsFCALL.programchange(sep_no, seq_no, data);
            break;
        case MIDI_PITCH_BEND:
            score->run_status = st;
            score->read_pos++;
            _SsFCALL.pitchbend(sep_no, seq_no);
            break;
        case MIDI_SYSTEM:
            score->run_status = MIDI_META;
            data = *score->read_pos++;
            if (data == MIDI_META_END) {
                ret = 1;
                _SsSeqGetEof(sep_no, seq_no, MIDI_META_END);
            } else {
                _SsFCALL.metaevent(sep_no, seq_no, data);
            }
            break;
        }
    } else {
        switch (score->run_status) {
        case MIDI_NOTE_ON:
            vel = *score->read_pos++;
            score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
            _SsFCALL.noteon(sep_no, seq_no, c, vel);
            break;
        case MIDI_CONTROL:
            _SsFCALL.control[0](sep_no, seq_no, c);
            break;
        case MIDI_PROGRAM:
            _SsFCALL.programchange(sep_no, seq_no, c);
            break;
        case MIDI_PITCH_BEND:
            _SsFCALL.pitchbend(sep_no, seq_no);
            break;
        case MIDI_META:
            if (c == MIDI_META_END) {
                ret = 1;
                _SsSeqGetEof(sep_no, seq_no, MIDI_META_END);
            } else {
                _SsFCALL.metaevent(sep_no, seq_no, c);
            }
            break;
        }
    }
    return ret;
}
