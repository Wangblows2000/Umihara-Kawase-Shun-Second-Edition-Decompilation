/* libsnd sstickmode.c: SsSetTickMode */

#include "libsnd/libsnd_int.h"
#include "psyq/libetc.h"

/* tick_mode: SS_TICK* or ticks per second; + SS_NOTICK: the program calls the tick */
void SsSetTickMode(long tick_mode)
{
    long vmode = GetVideoMode();

    if (tick_mode & SS_NOTICK) {
        _snd_seq_tick_env.manual_tick = 1;
        _snd_seq_tick_env.tick_mode = tick_mode & 0xFFF;
    } else {
        _snd_seq_tick_env.manual_tick = 0;
        _snd_seq_tick_env.tick_mode = tick_mode;
    }
    if (_snd_seq_tick_env.tick_mode < 6) {
        switch (_snd_seq_tick_env.tick_mode) {
        case SS_TICK50:
            VBLANK_MINUS = 50;
            if (vmode == MODE_PAL)
                _snd_seq_tick_env.tick_mode = SS_TICKVSYNC;
            else
                _snd_seq_tick_env.tick_mode = 50;
            break;
        case SS_TICK60:
            VBLANK_MINUS = 60;
            if (vmode == MODE_NTSC)
                _snd_seq_tick_env.tick_mode = SS_TICKVSYNC;
            else
                _snd_seq_tick_env.tick_mode = 60;
            break;
        case SS_TICK120:
            VBLANK_MINUS = 120;
            break;
        case SS_TICK240:
            VBLANK_MINUS = 240;
            break;
        case SS_TICKVSYNC:
            if (vmode == MODE_NTSC)
                VBLANK_MINUS = 60;
            else if (vmode == MODE_PAL)
                VBLANK_MINUS = 50;
            else
                VBLANK_MINUS = 60;
            break;
        case 0:
            if (vmode == MODE_NTSC)
                VBLANK_MINUS = 60;
            else if (vmode == MODE_PAL)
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
