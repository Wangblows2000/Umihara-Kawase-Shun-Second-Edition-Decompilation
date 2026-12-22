/* libsnd ssstart.c: starts the tick of the sequences */

#include "libsnd/libsnd_int.h"
#include "psyq/libapi.h"
#include "psyq/libetc.h"

extern long _snd_tick_toggle;

#define RCNT2_CLOCK (33868800 / 8) /* counts per second */

void _SsTrapIntrVSync(void);
void _SsSeqCalledTbyT_1per2(void);

/* Installs tick_cb for the tick mode: as vertical blank function or for the
   interrupts of root counter 2. mode 0: VSyncCallback may be used. */
void _SsStart(long mode)
{
    int wait;
    u_long spec;
    u_short target;

    for (wait = 0; wait < 1000; wait++)
        ;
    spec = RCntCNT2;
    target = RCNT2_CLOCK / 240;
    _snd_seq_tick_env.vsync_tick = 0;
    _snd_seq_tick_env.intr_no = INT_RCNT2;
    _snd_seq_tick_env.half_rate = 0;
    _snd_seq_tick_env.vsync_cb = NULL;
    switch (_snd_seq_tick_env.tick_mode) {
    case 0: /* no tick */
        _snd_seq_tick_env.intr_no = 127;
        return;
    case SS_TICK240:
        break;
    case SS_TICKVSYNC:
        _snd_seq_tick_env.intr_no = INT_VBLANK;
        if (mode == 0) {
            _snd_seq_tick_env.vsync_tick = 1;
        } else {
            spec = RCntCNT3;
            target = 1;
        }
        break;
    case SS_TICK120:
        target = RCNT2_CLOCK / 120;
        break;
    default:
        if (_snd_seq_tick_env.manual_tick != 0)
            return;
        if (_snd_seq_tick_env.tick_mode < 70) {
            target = (RCNT2_CLOCK / 2) / _snd_seq_tick_env.tick_mode;
            _snd_seq_tick_env.half_rate++;
        } else {
            target = RCNT2_CLOCK / _snd_seq_tick_env.tick_mode;
        }
        break;
    }
    if (_snd_seq_tick_env.vsync_tick != 0) {
        EnterCriticalSection();
        VSyncCallback(_snd_seq_tick_env.tick_cb);
    } else {
        EnterCriticalSection();
        ResetRCnt(spec);
        SetRCnt(spec, target, RCntMdINTR);
        if (_snd_seq_tick_env.intr_no == INT_VBLANK) {
            _snd_seq_tick_env.vsync_cb = InterruptCallback(INT_VBLANK, NULL);
            InterruptCallback(_snd_seq_tick_env.intr_no, _SsTrapIntrVSync);
        } else if (_snd_seq_tick_env.half_rate == 0) {
            InterruptCallback(_snd_seq_tick_env.intr_no, _snd_seq_tick_env.tick_cb);
        } else {
            InterruptCallback(_snd_seq_tick_env.intr_no, _SsSeqCalledTbyT_1per2);
        }
    }
    ExitCriticalSection();
}

void SsStart(void)
{
    _SsStart(1);
}

void SsStart2(void)
{
    _SsStart(0);
}

/* vertical blank handler: the old handler, then the tick */
void _SsTrapIntrVSync(void)
{
    if (_snd_seq_tick_env.vsync_cb != NULL) {
        _snd_seq_tick_env.vsync_cb();
    }
    _snd_seq_tick_env.tick_cb();
}

/* root counter handler for the slow ticks: every second interrupt */
void _SsSeqCalledTbyT_1per2(void)
{
    if (_snd_tick_toggle == 0) {
        _snd_tick_toggle = 1;
    } else {
        _snd_tick_toggle = 0;
        _snd_seq_tick_env.tick_cb();
    }
}
