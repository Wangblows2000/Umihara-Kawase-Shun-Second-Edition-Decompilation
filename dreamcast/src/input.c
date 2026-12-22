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
#include <dc/maple.h>
#include <dc/maple/controller.h>

#include "game/input.h"
#include "platform_dc.h"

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

/* Returns the PAD_* bits of the first controller; 0 without one. */
unsigned long InputReadPad(void) {
    maple_device_t *device = maple_enum_type(0, MAPLE_FUNC_CONTROLLER);
    cont_state_t *state;
    unsigned int pad = 0;
    unsigned int i;

    if (device == NULL) {
        return 0;
    }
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
