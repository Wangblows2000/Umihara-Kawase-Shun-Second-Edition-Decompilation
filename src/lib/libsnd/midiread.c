#include "libsnd/libsnd_int.h"

long _SsGetSeqData(short sep_no, short seq_no);
void _SsSndNextSep(short sep_no, short seq_no);
void _SsVmSeqKeyOff(short seq_sep_no);

/* _SsSndPlay */
void _SsSeqPlay(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = _ss_score[sep_no] + seq_no;
    long t;

    if (score->delta_value - score->unk54 > 0) {
        if (score->unk52 > 0) {
            score->unk52--;
        } else if (score->unk52 == 0) {
            score->unk52 = score->unk54;
            score->delta_value--;
        } else {
            score->delta_value -= score->unk54;
        }
    } else if (score->unk54 >= score->delta_value) {
        t = score->delta_value;
        do {
            do {
                _SsGetSeqData(sep_no, seq_no);
            } while (score->delta_value == 0);
            t += score->delta_value;
        } while (t < score->unk54);
        score->delta_value = t - score->unk54;
    }
}

/* _SsSndNextSep? end-of-sequence handling */
void _SsSeqGetEof(short sep_no, short seq_no, u_char data)
{
    SEQ_STRUCT *score = _ss_score[sep_no] + seq_no;

    score->unk21++;
    if (score->unk20 == 0) {
        score->unk88 = 0;
        score->unk1C = 0;
        score->delta_value = 0;
        if (_ss_score[sep_no][seq_no].flags & 0x400) {
            score->read_pos = score->unk0C;
        } else {
            score->read_pos = score->loop_pos;
        }
    } else if (score->unk21 < score->unk20) {
        score->unk88 = 0;
        score->unk1C = 0;
        score->delta_value = 0;
        if (_ss_score[sep_no][seq_no].flags & 0x400) {
            score->read_pos = score->unk0C;
            score->unk08 = score->unk0C;
        } else {
            score->read_pos = score->loop_pos;
            score->unk08 = score->loop_pos;
        }
    } else {
        _ss_score[sep_no][seq_no].flags &= ~1;
        _ss_score[sep_no][seq_no].flags &= ~8;
        _ss_score[sep_no][seq_no].flags &= ~2;
        _ss_score[sep_no][seq_no].flags |= 0x200;
        _ss_score[sep_no][seq_no].flags |= 4;
        score->unk14 = 0;
        if (_ss_score[sep_no][seq_no].flags & 0x400) {
            score->unk08 = score->unk0C;
        } else {
            score->unk08 = score->loop_pos;
        }
        if (score->unk22 != -1) {
            score->unk14 = 0;
            _SsSndNextSep(score->unk22, score->unk23);
            _SsVmSeqKeyOff(sep_no | (seq_no << 8));
        }
        _SsVmSeqKeyOff(sep_no | (seq_no << 8));
        score->delta_value = score->unk54;
    }
}

typedef struct {
    void (*noteon)();
    void (*programchange)();
    void (*pitchbend)();
    void (*metaevent)();
    void (*control[13])();
    void (*ccentry[20])();
} SsFCALL;

extern SsFCALL _SsFCALL; /* _SsFCALL */
long _SsReadDeltaValue(short sep_no, short seq_no); /* _SsReadDeltaValue */

/* _SsGetSeqData */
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
    if ((_ss_score[sep_no][seq_no].flags & 0x401) == 0x401
        && score->read_pos == (u_char *)score->unk10 + 1) {
        _SsSeqGetEof(sep_no, seq_no, ((u_char *)score->unk10)[1]);
        return -1;
    }
    if (c & 0x80) {
        score->channel = c & 0xF;
        st = c & 0xF0;
        switch (st) {
        case 0x90:
            score->unk16 = st;
            note = *score->read_pos++;
            vel = *score->read_pos++;
            score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
            _SsFCALL.noteon(sep_no, seq_no, note, vel);
            break;
        case 0xB0:
            score->unk16 = st;
            data = *score->read_pos++;
            _SsFCALL.control[0](sep_no, seq_no, data);
            break;
        case 0xC0:
            score->unk16 = st;
            data = *score->read_pos++;
            _SsFCALL.programchange(sep_no, seq_no, data);
            break;
        case 0xE0:
            score->unk16 = st;
            score->read_pos++;
            _SsFCALL.pitchbend(sep_no, seq_no);
            break;
        case 0xF0:
            score->unk16 = 0xFF;
            data = *score->read_pos++;
            if (data == 0x2F) {
                ret = 1;
                _SsSeqGetEof(sep_no, seq_no, 0x2F);
            } else {
                _SsFCALL.metaevent(sep_no, seq_no, data);
            }
            break;
        }
    } else {
        switch (score->unk16) {
        case 0x90:
            vel = *score->read_pos++;
            score->delta_value = _SsReadDeltaValue(sep_no, seq_no);
            _SsFCALL.noteon(sep_no, seq_no, c, vel);
            break;
        case 0xB0:
            _SsFCALL.control[0](sep_no, seq_no, c);
            break;
        case 0xC0:
            _SsFCALL.programchange(sep_no, seq_no, c);
            break;
        case 0xE0:
            _SsFCALL.pitchbend(sep_no, seq_no);
            break;
        case 0xFF:
            if (c == 0x2F) {
                ret = 1;
                _SsSeqGetEof(sep_no, seq_no, 0x2F);
            } else {
                _SsFCALL.metaevent(sep_no, seq_no, c);
            }
            break;
        }
    }
    return ret;
}
