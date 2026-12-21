#include "lib.h"

/* libsnd SsSetTickMode */

typedef struct {
    long tick_mode;
    long manual_tick;
} SndSeqTickEnv;

extern SndSeqTickEnv D_8007EE08; /* _snd_seq_tick_env */
extern long D_800BB86C;          /* VSync rate */
extern int func_8005B018(void);  /* GetVideoMode */

/* SsSetTickMode */
void func_80061964(long tick_mode)
{
    long vmode = func_8005B018();

    if (tick_mode & 0x1000) {
        D_8007EE08.manual_tick = 1;
        D_8007EE08.tick_mode = tick_mode & 0xFFF;
    } else {
        D_8007EE08.manual_tick = 0;
        D_8007EE08.tick_mode = tick_mode;
    }
    if (D_8007EE08.tick_mode < 6) {
        switch (D_8007EE08.tick_mode) {
        case 4:
            D_800BB86C = 50;
            if (vmode == 1)
                D_8007EE08.tick_mode = 5;
            else
                D_8007EE08.tick_mode = 50;
            break;
        case 1:
            D_800BB86C = 60;
            if (vmode == 0)
                D_8007EE08.tick_mode = 5;
            else
                D_8007EE08.tick_mode = 60;
            break;
        case 3:
            D_800BB86C = 120;
            break;
        case 2:
            D_800BB86C = 240;
            break;
        case 5:
            if (vmode == 0)
                D_800BB86C = 60;
            else if (vmode == 1)
                D_800BB86C = 50;
            else
                D_800BB86C = 60;
            break;
        case 0:
            if (vmode == 0)
                D_800BB86C = 60;
            else if (vmode == 1)
                D_800BB86C = 50;
            else
                D_800BB86C = 60;
            break;
        default:
            D_800BB86C = 60;
            break;
        }
    } else {
        D_800BB86C = D_8007EE08.tick_mode;
    }
}
