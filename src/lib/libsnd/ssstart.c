#include "lib.h"

typedef struct {
    long tick_mode;       /* 0x00 */
    long manual_tick;     /* 0x04 */
    void (*tick_cb)();    /* 0x08 */
    void (*vsync_cb)();   /* 0x0C */
    char vsync_tick;      /* 0x10 */
    char unk11;           /* 0x11 */
    char alarm_tick;      /* 0x12 */
} SndSeqTickEnv;

extern SndSeqTickEnv _snd_seq_tick_env; /* _snd_seq_tick_env */

extern void EnterCriticalSection(void);                                   /* EnterCriticalSection */
extern void ExitCriticalSection(void);                                   /* ExitCriticalSection */
extern void (*InterruptCallback(int irq, void (*f)()))();              /* InterruptCallback */
extern int VSyncCallback(void (*f)());                             /* VSyncCallback */
extern long SetRCnt(u_long spec, u_short target, long mode); /* SetRCnt */
extern long ResetRCnt(u_long spec);                            /* ResetRCnt */

void _SsTrapIntrVSync(void);
void _SsSeqCalledTbyT_1per2(void);

/* _SsStart */
void _SsStart(long mode)
{
    int wait;
    u_long spec;
    u_short target;

    for (wait = 0; wait < 1000; wait++)
        ;
    spec = 0xF2000002;
    target = 0x44E8;
    _snd_seq_tick_env.vsync_tick = 0;
    _snd_seq_tick_env.alarm_tick = 6;
    _snd_seq_tick_env.unk11 = 0;
    _snd_seq_tick_env.vsync_cb = NULL;
    switch (_snd_seq_tick_env.tick_mode) {
    case 0:
        _snd_seq_tick_env.alarm_tick = 127;
        return;
    case 2:
        break;
    case 5:
        _snd_seq_tick_env.alarm_tick = 0;
        if (mode == 0) {
            _snd_seq_tick_env.vsync_tick = 1;
        } else {
            spec = 0xF2000003;
            target = 1;
        }
        break;
    case 3:
        target = 0x89D0;
        break;
    default:
        if (_snd_seq_tick_env.manual_tick != 0)
            return;
        if (_snd_seq_tick_env.tick_mode < 70) {
            target = 0x204CC0 / _snd_seq_tick_env.tick_mode;
            _snd_seq_tick_env.unk11++;
        } else {
            target = 0x409980 / _snd_seq_tick_env.tick_mode;
        }
        break;
    }
    if (_snd_seq_tick_env.vsync_tick != 0) {
        EnterCriticalSection();
        VSyncCallback(_snd_seq_tick_env.tick_cb);
    } else {
        EnterCriticalSection();
        ResetRCnt(spec);
        SetRCnt(spec, target, 0x1000);
        if (_snd_seq_tick_env.alarm_tick == 0) {
            _snd_seq_tick_env.vsync_cb = InterruptCallback(0, NULL);
            InterruptCallback(_snd_seq_tick_env.alarm_tick, _SsTrapIntrVSync);
        } else if (_snd_seq_tick_env.unk11 == 0) {
            InterruptCallback(_snd_seq_tick_env.alarm_tick, _snd_seq_tick_env.tick_cb);
        } else {
            InterruptCallback(_snd_seq_tick_env.alarm_tick, _SsSeqCalledTbyT_1per2);
        }
    }
    ExitCriticalSection();
}

/* SsStart */
void SsStart(void)
{
    _SsStart(1);
}

/* SsStart2 */
void SsStart2(void)
{
    _SsStart(0);
}

extern long _snd_tick_toggle;

/* _SsTrapIntrVSync */
void _SsTrapIntrVSync(void)
{
    if (_snd_seq_tick_env.vsync_cb != NULL) {
        _snd_seq_tick_env.vsync_cb();
    }
    _snd_seq_tick_env.tick_cb();
}

/* _SsSeqCalledTbyT_1per2 */
void _SsSeqCalledTbyT_1per2(void)
{
    if (_snd_tick_toggle == 0) {
        _snd_tick_toggle = 1;
    } else {
        _snd_tick_toggle = 0;
        _snd_seq_tick_env.tick_cb();
    }
}
