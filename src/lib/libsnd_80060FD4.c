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

extern void func_80051564(void);                                   /* EnterCriticalSection */
extern void func_80051574(void);                                   /* ExitCriticalSection */
extern void (*func_8005A504(int irq, void (*f)()))();              /* InterruptCallback */
extern int func_8005A564(void (*f)());                             /* VSyncCallback */
extern long func_800612E4(u_long spec, u_short target, long mode); /* SetRCnt */
extern long func_8006141C(u_long spec);                            /* ResetRCnt */

void func_80061244(void);
void func_80061290(void);

/* _SsStart */
void func_80060FD4(long mode)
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
        func_80051564();
        func_8005A564(D_8007EE08.tick_cb);
    } else {
        func_80051564();
        func_8006141C(spec);
        func_800612E4(spec, target, 0x1000);
        if (D_8007EE08.alarm_tick == 0) {
            D_8007EE08.vsync_cb = func_8005A504(0, NULL);
            func_8005A504(D_8007EE08.alarm_tick, func_80061244);
        } else if (D_8007EE08.unk11 == 0) {
            func_8005A504(D_8007EE08.alarm_tick, D_8007EE08.tick_cb);
        } else {
            func_8005A504(D_8007EE08.alarm_tick, func_80061290);
        }
    }
    func_80051574();
}

/* SsStart */
void func_80061204(void)
{
    func_80060FD4(1);
}

/* SsStart2 */
void func_80061224(void)
{
    func_80060FD4(0);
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
