/* Vertical blank of the Dreamcast version: VSync and its callback.

   The interrupt only wakes a thread with a higher priority than the game. This
   thread runs the callback, which starts the drawing, reads the controller and
   runs the sound: as on the original it interrupts the game wherever it is, but
   it can wait for the PVR. */
#include <arch/timer.h>
#include <dc/vblank.h>
#include <kos/genwait.h>
#include <kos/irq.h>
#include <kos/thread.h>

#include "platform_dc.h"
#include "vmu_lcd.h"

/* Above all others: KallistiOS moves a thread that has waited for a long time up step by step, but not over 0. */
#define VBLANK_PRIORITY (-1)
#define VBLANK_STACK (64 * 1024)

#define SCHEDULER_TICK 10 /* milliseconds, as in KallistiOS */

/* VSync gives times in horizontal blanks, 15734 in a second */
#define HBLANKS_PER_SECOND 15734

/* A picture for the VMU has to arrive before the next vertical blank, 16.7 ms after the last one: it is only sent in
   this first part of the time, in microseconds. */
#define VMU_SEND_TIME 10000

void SoundTick(void);
void VSyncHandler(void);

static volatile int gBlankCount;   /* vertical blanks since the start */
static volatile uint32_t gBlankTime; /* time of the last one in microseconds */
static volatile int gBlankStarted; /* gBlankCount when the callback last began */
static volatile int gBlankHandled; /* and when it last ended */
static int gLastWaited;            /* gBlankHandled at the last VSync that waited */
static uint64_t gLastTime;         /* time of it in microseconds */
static void (*volatile gCallback)(void);

static void VBlankInterrupt(uint32_t code, void *data) {
    (void)code;
    (void)data;
    gBlankCount++;
    gBlankTime = (uint32_t)timer_us_gettime64();
    GfxBlankBegin();
    genwait_wake_all((void *)&gBlankCount);
    thd_schedule(true); /* at once, not with the next timer interrupt */
}

/* Regular call of the scheduler. That of KallistiOS gives the time to another thread even if this has a lower priority;
   then the game would run for 10 ms in the middle of the callback, when the callback may be changing the state of the
   music, and the callback would be late. */
static void SchedulerTick(irq_context_t *context) {
    (void)context;
    thd_schedule(true);
    timer_primary_wakeup(SCHEDULER_TICK);
}

static void *VBlankThread(void *arg) {
    int seen = 0;

    (void)arg;
    for (;;) {
        void (*callback)(void);
        int state = irq_disable();

        while (gBlankCount == seen) {
            genwait_wait((void *)&gBlankCount, "vblank", 0);
        }
        seen = gBlankCount;
        gBlankStarted = seen;
        irq_restore(state);
        callback = gCallback;
        if (callback != NULL) {
            callback();
        }
        GfxVBlank();
        /* Blanks that passed while the callback waited for the PVR: the frame takes
           longer, but the music keeps its speed. */
        for (; seen != gBlankCount; seen++) {
            if (callback == VSyncHandler) {
                SoundTick();
            }
        }
        VmuLcdUpdate((uint32_t)timer_us_gettime64() - gBlankTime < VMU_SEND_TIME);
        gBlankStarted = seen;
        gBlankHandled = seen;
        genwait_wake_all((void *)&gBlankHandled);
    }
    return NULL;
}

void TimerInit(void) {
    kthread_attr_t attributes = {0};

    attributes.create_detached = true;
    attributes.stack_size = VBLANK_STACK;
    attributes.prio = VBLANK_PRIORITY;
    attributes.label = "vblank";
    timer_primary_set_callback(SchedulerTick);
    vblank_handler_add(VBlankInterrupt, NULL);
    thd_create_ex(&attributes, VBlankThread, NULL);
    gLastTime = timer_us_gettime64();
}

/* waits until the callback has run for blank number count */
static void BlankWait(int count) {
    int state = irq_disable();

    while (gBlankHandled - count < 0) {
        genwait_wait((void *)&gBlankHandled, "vsync", 0);
    }
    irq_restore(state);
}

void TimerWaitBlank(void) {
    BlankWait(gBlankHandled + 1);
}

/* See psyq/libetc.h. */
int VSync(int mode) {
    uint64_t now;
    int time;

    if (mode < 0) {
        return gBlankCount;
    }
    now = timer_us_gettime64();
    time = (int)((now - gLastTime) * HBLANKS_PER_SECOND / 1000000);
    if (mode != 1) {
        if (mode > 1) {
            BlankWait(gLastWaited + mode - 1);
        }
        /* A callback that runs now and waits for something is too old: it did not see that a frame is ready. */
        BlankWait(gBlankStarted + 1);
        gLastWaited = gBlankHandled;
        gLastTime = timer_us_gettime64();
    }
    return time;
}

void *VSyncCallback(void (*func)()) {
    void (*old)(void) = gCallback;

    gCallback = func;
    return old;
}
