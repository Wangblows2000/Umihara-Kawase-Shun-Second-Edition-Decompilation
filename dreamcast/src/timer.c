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

/* above all other threads of the game */
#define VBLANK_PRIORITY (PRIO_DEFAULT - 5)
#define VBLANK_STACK (64 * 1024)

/* VSync gives times in horizontal blanks, 15734 in a second */
#define HBLANKS_PER_SECOND 15734

void SoundTick(void);
void VSyncHandler(void);

static volatile int gBlankCount;   /* vertical blanks since the start */
static volatile int gBlankHandled; /* gBlankCount when the callback last ended */
static int gLastWaited;            /* gBlankHandled at the last VSync that waited */
static uint64_t gLastTime;         /* time of it in microseconds */
static void (*volatile gCallback)(void);

static void VBlankInterrupt(uint32_t code, void *data) {
    (void)code;
    (void)data;
    gBlankCount++;
    genwait_wake_all((void *)&gBlankCount);
    thd_schedule(true); /* at once, not with the next timer interrupt */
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
        BlankWait(gBlankHandled + 1);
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
