/* Controller of the Dreamcast version. The buttons get the bits that the game
   expects from PadRead:

     directional pad  directions
     A                cross: jump, back
     X, B             square and circle: cast the line, choose
     L, R             L1 and R1: cast up to the left and right
     L, R with the analog stick pulled down
                      L2 and R2: cast down to the left and right
     Start            start: pause
     Y                select: the menu of the pause

   The original has triangle as a second jump button; Y takes its place because
   the controller has no select button. */
#include <dc/asic.h>
#include <dc/maple.h>
#include <dc/maple/controller.h>
#include <kos/genwait.h>
#include <kos/irq.h>
#include <kos/thread.h>

#include "game/input.h"
#include "platform_dc.h"

#define ANSWER_TIMEOUT 3 /* milliseconds; longer only while a VMU is written */
#define TRIGGER_PRESSED 64 /* of 255 */
#define STICK_DOWN 64      /* of 127 */

typedef struct {
    unsigned int button;
    unsigned int pad;
} ButtonMap;

static const ButtonMap kButtonMap[] = {
    {CONT_DPAD_UP, PAD_UP}, {CONT_DPAD_DOWN, PAD_DOWN}, {CONT_DPAD_LEFT, PAD_LEFT}, {CONT_DPAD_RIGHT, PAD_RIGHT},
    {CONT_A, PAD_CANCEL},   {CONT_X, PAD_CONFIRM},      {CONT_B, PAD_CIRCLE},       {CONT_START, PAD_START},
    {CONT_Y, PAD_SELECT},   {CONT_C, PAD_L2},           {CONT_Z, PAD_R2},           {CONT_D, PAD_SELECT},
};

static asic_evt_handler_entry_t gAnswerHandler; /* that of KallistiOS */
static volatile int gIsWaiting;

static void AnswerInterrupt(uint32_t code, void *data) {
    (void)data;
    gAnswerHandler.hdl(code, gAnswerHandler.data);
    if (gIsWaiting) {
        gIsWaiting = 0;
        genwait_wake_all((void *)&gIsWaiting);
        thd_schedule(true); /* at once, not with the next timer interrupt */
    }
}

/* KallistiOS asks the controllers at the start of each vertical blank. Their answer may come after the frame has been
   sent to the PVR; without waiting for it the buttons would sometimes be those of the frame before. The threads of sound
   and disc can run meanwhile. */
static void AnswerWait(void) {
    int state = irq_disable();

    if (gAnswerHandler.hdl == NULL) {
        gAnswerHandler = asic_evt_set_handler(ASIC_EVT_MAPLE_DMA, AnswerInterrupt, NULL);
    }
    if (maple_dma_in_progress()) {
        gIsWaiting = 1;
        genwait_wait((void *)&gIsWaiting, "controller", ANSWER_TIMEOUT);
        gIsWaiting = 0;
    }
    irq_restore(state);
}

/* Returns the PAD_* bits of the first controller; 0 without one. */
unsigned long InputReadPad(void) {
    maple_device_t *device = maple_enum_type(0, MAPLE_FUNC_CONTROLLER);
    cont_state_t *state;
    unsigned int pad = 0;
    unsigned int i;

    if (device == NULL) {
        return 0;
    }
    AnswerWait();
    state = maple_dev_status(device);
    if (state == NULL) {
        return 0;
    }
    for (i = 0; i < sizeof(kButtonMap) / sizeof(kButtonMap[0]); i++) {
        if (state->buttons & kButtonMap[i].button) {
            pad |= kButtonMap[i].pad;
        }
    }
    if (state->ltrig >= TRIGGER_PRESSED) {
        pad |= state->joyy >= STICK_DOWN ? PAD_L2 : PAD_L1;
    }
    if (state->rtrig >= TRIGGER_PRESSED) {
        pad |= state->joyy >= STICK_DOWN ? PAD_R2 : PAD_R1;
    }
    return pad;
}

/* id: only 0 is used */
u_long PadRead(int id) {
    (void)id;
    return InputReadPad();
}
