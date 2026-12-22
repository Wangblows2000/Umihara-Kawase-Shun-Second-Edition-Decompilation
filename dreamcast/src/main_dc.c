/* Start of the Dreamcast version. */
#include <kos.h>
#include <dc/video.h>

#include "disc_dc.h"
#include "gfx_dc.h"
#include "platform_dc.h"

KOS_INIT_FLAGS(INIT_DEFAULT);

/* The movie player and the name entry keep buffers on the stack; 73 KB is the most that was measured. */
#define GAME_STACK (256 * 1024)

/* main of src/main/main.c */
void GameMain(void);

static void *GameThread(void *arg) {
    (void)arg;
    GameMain();
    return NULL;
}

void PlatformFatalError(void) {
    irq_disable();
    vid_border_color(255, 0, 0);
    PVR_SET(PVR_VIDEO_CFG, PVR_GET(PVR_VIDEO_CFG) | 8); /* only the border color */
    for (;;) {
    }
}

int main(int argc, char **argv) {
    kthread_attr_t attributes = {0};

    (void)argc;
    (void)argv;
    /* The renderer frees a texture when the video memory is full, which is normal. KallistiOS would send an error message
       to the serial port each time, and that takes several milliseconds. */
    dbglog_set_level(DBG_CRITICAL);
    GfxInit();
    TimerInit();
    DiscCacheInit();
    WarmupInit();
    attributes.stack_size = GAME_STACK;
    attributes.prio = PRIO_DEFAULT;
    attributes.label = "game";
    thd_join(thd_create_ex(&attributes, GameThread, NULL), NULL);
    return 0;
}
