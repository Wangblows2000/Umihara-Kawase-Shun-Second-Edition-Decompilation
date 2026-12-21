#include "snd_int.h"

long func_8005D7D4(short sep_no, short seq_no);
void func_8005DC34(short sep_no, short seq_no);
void func_80066164(short seq_sep_no);

/* _SsSndPlay */
void func_8005D494(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = D_800BB870[sep_no] + seq_no;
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
                func_8005D7D4(sep_no, seq_no);
            } while (score->delta_value == 0);
            t += score->delta_value;
        } while (t < score->unk54);
        score->delta_value = t - score->unk54;
    }
}

/* _SsSndNextSep? end-of-sequence handling */
void func_8005D590(short sep_no, short seq_no, u_char data)
{
    SEQ_STRUCT *score = D_800BB870[sep_no] + seq_no;

    score->unk21++;
    if (score->unk20 == 0) {
        score->unk88 = 0;
        score->unk1C = 0;
        score->delta_value = 0;
        if (D_800BB870[sep_no][seq_no].flags & 0x400) {
            score->read_pos = score->unk0C;
        } else {
            score->read_pos = score->loop_pos;
        }
    } else if (score->unk21 < score->unk20) {
        score->unk88 = 0;
        score->unk1C = 0;
        score->delta_value = 0;
        if (D_800BB870[sep_no][seq_no].flags & 0x400) {
            score->read_pos = score->unk0C;
            score->unk08 = score->unk0C;
        } else {
            score->read_pos = score->loop_pos;
            score->unk08 = score->loop_pos;
        }
    } else {
        D_800BB870[sep_no][seq_no].flags &= ~1;
        D_800BB870[sep_no][seq_no].flags &= ~8;
        D_800BB870[sep_no][seq_no].flags &= ~2;
        D_800BB870[sep_no][seq_no].flags |= 0x200;
        D_800BB870[sep_no][seq_no].flags |= 4;
        score->unk14 = 0;
        if (D_800BB870[sep_no][seq_no].flags & 0x400) {
            score->unk08 = score->unk0C;
        } else {
            score->unk08 = score->loop_pos;
        }
        if (score->unk22 != -1) {
            score->unk14 = 0;
            func_8005DC34(score->unk22, score->unk23);
            func_80066164(sep_no | (seq_no << 8));
        }
        func_80066164(sep_no | (seq_no << 8));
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
} _SsFCALL;

extern _SsFCALL D_800BB7D0; /* _SsFCALL */
long func_8005DB84(short sep_no, short seq_no); /* _SsReadDeltaValue */

/* _SsGetSeqData */
long func_8005D7D4(short sep_no, short seq_no)
{
    SEQ_STRUCT *score = D_800BB870[sep_no] + seq_no;
    u_char c;    /* status byte, or first data byte under running status */
    u_char vel;
    u_char note;
    u_char data; /* control / program number or meta event type */
    long st;
    long ret = 0;

    c = *score->read_pos++;
    if ((D_800BB870[sep_no][seq_no].flags & 0x401) == 0x401
        && score->read_pos == (u_char *)score->unk10 + 1) {
        func_8005D590(sep_no, seq_no, ((u_char *)score->unk10)[1]);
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
            score->delta_value = func_8005DB84(sep_no, seq_no);
            D_800BB7D0.noteon(sep_no, seq_no, note, vel);
            break;
        case 0xB0:
            score->unk16 = st;
            data = *score->read_pos++;
            D_800BB7D0.control[0](sep_no, seq_no, data);
            break;
        case 0xC0:
            score->unk16 = st;
            data = *score->read_pos++;
            D_800BB7D0.programchange(sep_no, seq_no, data);
            break;
        case 0xE0:
            score->unk16 = st;
            score->read_pos++;
            D_800BB7D0.pitchbend(sep_no, seq_no);
            break;
        case 0xF0:
            score->unk16 = 0xFF;
            data = *score->read_pos++;
            if (data == 0x2F) {
                ret = 1;
                func_8005D590(sep_no, seq_no, 0x2F);
            } else {
                D_800BB7D0.metaevent(sep_no, seq_no, data);
            }
            break;
        }
    } else {
        switch (score->unk16) {
        case 0x90:
            vel = *score->read_pos++;
            score->delta_value = func_8005DB84(sep_no, seq_no);
            D_800BB7D0.noteon(sep_no, seq_no, c, vel);
            break;
        case 0xB0:
            D_800BB7D0.control[0](sep_no, seq_no, c);
            break;
        case 0xC0:
            D_800BB7D0.programchange(sep_no, seq_no, c);
            break;
        case 0xE0:
            D_800BB7D0.pitchbend(sep_no, seq_no);
            break;
        case 0xFF:
            if (c == 0x2F) {
                ret = 1;
                func_8005D590(sep_no, seq_no, 0x2F);
            } else {
                D_800BB7D0.metaevent(sep_no, seq_no, c);
            }
            break;
        }
    }
    return ret;
}
