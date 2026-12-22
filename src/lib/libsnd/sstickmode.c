#include "lib.h"

/* libsnd SsSetTickMode */

typedef struct {
    long tick_mode;
    long manual_tick;
} SndSeqTickEnv;

extern SndSeqTickEnv _snd_seq_tick_env; /* _snd_seq_tick_env */
extern long VBLANK_MINUS;          /* VSync rate */
extern int GetVideoMode(void);  /* GetVideoMode */

/* SsSetTickMode */
void SsSetTickMode(long tick_mode)
{
    long vmode = GetVideoMode();

    if (tick_mode & 0x1000) {
        _snd_seq_tick_env.manual_tick = 1;
        _snd_seq_tick_env.tick_mode = tick_mode & 0xFFF;
    } else {
        _snd_seq_tick_env.manual_tick = 0;
        _snd_seq_tick_env.tick_mode = tick_mode;
    }
    if (_snd_seq_tick_env.tick_mode < 6) {
        switch (_snd_seq_tick_env.tick_mode) {
        case 4:
            VBLANK_MINUS = 50;
            if (vmode == 1)
                _snd_seq_tick_env.tick_mode = 5;
            else
                _snd_seq_tick_env.tick_mode = 50;
            break;
        case 1:
            VBLANK_MINUS = 60;
            if (vmode == 0)
                _snd_seq_tick_env.tick_mode = 5;
            else
                _snd_seq_tick_env.tick_mode = 60;
            break;
        case 3:
            VBLANK_MINUS = 120;
            break;
        case 2:
            VBLANK_MINUS = 240;
            break;
        case 5:
            if (vmode == 0)
                VBLANK_MINUS = 60;
            else if (vmode == 1)
                VBLANK_MINUS = 50;
            else
                VBLANK_MINUS = 60;
            break;
        case 0:
            if (vmode == 0)
                VBLANK_MINUS = 60;
            else if (vmode == 1)
                VBLANK_MINUS = 50;
            else
                VBLANK_MINUS = 60;
            break;
        default:
            VBLANK_MINUS = 60;
            break;
        }
    } else {
        VBLANK_MINUS = _snd_seq_tick_env.tick_mode;
    }
}
