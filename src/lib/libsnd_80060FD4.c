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

extern SndSeqTickEnv D_8007EE08; /* _snd_seq_tick_env */

extern void EnterCriticalSection(void);                                   /* EnterCriticalSection */
extern void ExitCriticalSection(void);                                   /* ExitCriticalSection */
extern void (*InterruptCallback(int irq, void (*f)()))();              /* InterruptCallback */
extern int VSyncCallback(void (*f)());                             /* VSyncCallback */
extern long func_800612E4(u_long spec, u_short target, long mode); /* SetRCnt */
extern long func_8006141C(u_long spec);                            /* ResetRCnt */

void func_80061244(void);
void func_80061290(void);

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
    D_8007EE08.vsync_tick = 0;
    D_8007EE08.alarm_tick = 6;
    D_8007EE08.unk11 = 0;
    D_8007EE08.vsync_cb = NULL;
    switch (D_8007EE08.tick_mode) {
    case 0:
        D_8007EE08.alarm_tick = 127;
        return;
    case 2:
        break;
    case 5:
        D_8007EE08.alarm_tick = 0;
        if (mode == 0) {
            D_8007EE08.vsync_tick = 1;
        } else {
            spec = 0xF2000003;
            target = 1;
        }
        break;
    case 3:
        target = 0x89D0;
        break;
    default:
        if (D_8007EE08.manual_tick != 0)
            return;
        if (D_8007EE08.tick_mode < 70) {
            target = 0x204CC0 / D_8007EE08.tick_mode;
            D_8007EE08.unk11++;
        } else {
            target = 0x409980 / D_8007EE08.tick_mode;
        }
        break;
    }
    if (D_8007EE08.vsync_tick != 0) {
        EnterCriticalSection();
        VSyncCallback(D_8007EE08.tick_cb);
    } else {
        EnterCriticalSection();
        func_8006141C(spec);
        func_800612E4(spec, target, 0x1000);
        if (D_8007EE08.alarm_tick == 0) {
            D_8007EE08.vsync_cb = InterruptCallback(0, NULL);
            InterruptCallback(D_8007EE08.alarm_tick, func_80061244);
        } else if (D_8007EE08.unk11 == 0) {
            InterruptCallback(D_8007EE08.alarm_tick, D_8007EE08.tick_cb);
        } else {
            InterruptCallback(D_8007EE08.alarm_tick, func_80061290);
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

extern long D_8007EE1C;

/* _SsTrapIntrVSync */
void func_80061244(void)
{
    if (D_8007EE08.vsync_cb != NULL) {
        D_8007EE08.vsync_cb();
    }
    D_8007EE08.tick_cb();
}

/* _SsSeqCalledTbyT_1per2 */
void func_80061290(void)
{
    if (D_8007EE1C == 0) {
        D_8007EE1C = 1;
    } else {
        D_8007EE1C = 0;
        D_8007EE08.tick_cb();
    }
}
