/* The display of the VMU, 48x32 pixels in black and white: field number and lives while the player is in the game, else
   a fish that walks from the left to the right.

   Everything happens in the thread of the vertical blank, right after the controller was read. The KallistiOS driver
   sends its requests at the start of each vertical blank, and only if the bus is free; the game waits for the answer of
   the controller then. A picture in the same package would make this wait longer, one that is still on its way would
   even delay the buttons by a frame. So a picture gets a transfer of its own, which begins after the buttons have
   arrived and ends long before the next vertical blank: 205 bytes with 2 Mbit/s take 0.8 ms, the answer and the pauses
   between are short, and a device that does not answer is given up after 1 ms. At most one picture is sent per vertical
   blank; several displays take turns.

   The driver function vmu_draw_lcd is not used because it only puts the picture into the package of the next vertical
   blank, and because it shares its buffer with the accesses to the memory card. */
#include <string.h>

#include <arch/timer.h>
#include <dc/maple.h>
#include <dc/maple/vmu.h>
#include <kos/irq.h>

#include "vmu_art.h"
#include "vmu_lcd.h"

#define WIDTH VMU_SCREEN_WIDTH
#define HEIGHT VMU_SCREEN_HEIGHT
#define ROW_BYTES (WIDTH / 8)

#define SLOTS_PER_PORT 2
#define SLOT_COUNT (MAPLE_PORT_COUNT * SLOTS_PER_PORT)

/* what an original VMU says about its clock; cards without a display claim to have one, but give another value here */
#define VMU_CLOCK_DATA 0x403f7e7e

#define FISH_STEP_BLANKS 6 /* 10 steps per second */
#define FISH_STEP_PIXELS 2
#define FLASH_BLANKS 60 /* after a change the row of the number is inverted three times */
#define FLASH_HALF_PERIOD 10
#define RETRY_BLANKS 60 /* after an error */

/* columns and rows of the numbers */
#define TENS_X 24
#define ONES_X 36
#define ROW_HEIGHT (HEIGHT / 2)
#define LABEL_Y 4
#define ICON_Y (ROW_HEIGHT + 1)
#define TIMES_X 19
#define TIMES_Y (ROW_HEIGHT + 7)

/* "FIELD" and the sign between icon and number, with the thick strokes of the font of the game */
static const char *const kLabel[] = {
    "####.##.####.##...###.",
    "##...##.##...##...##.#",
    "##...##.##...##...##.#",
    "###..##.###..##...##.#",
    "##...##.##...##...##.#",
    "##...##.##...##...##.#",
    "##...##.####.####.###.",
    NULL,
};
static const char *const kTimes[] = {"#.#", ".#.", "#.#", NULL};

typedef struct {
    int isPresent;
    int version; /* of the picture that the display has; 0 = none */
    int wait;    /* vertical blanks until the next try after an error */
} Slot;

volatile VmuLcdState gVmuLcdState;

/* set by the game */
static volatile int gFieldNumber;
static const short *volatile gLives; /* NULL = the fish */
static volatile int gFishDelay;      /* vertical blanks until gLives becomes NULL, 0 = none */
static volatile int gHoldCount;

static uint64_t gPicture[HEIGHT]; /* the highest bit is the left pixel, 1 = black */
static int gVersion;              /* counts the pictures */
static int gFishTimer;
static int gFieldFlash; /* vertical blanks left */
static int gLivesFlash;

static Slot gSlots[SLOT_COUNT];
static int gNextSlot;
static maple_frame_t gFrame;
static Slot *gFrameSlot;
static int gFrameVersion;
static uint64_t gFrameStart;

void VmuLcdShowField(int number, const short *lives) {
    int state = irq_disable();

    gFieldNumber = number;
    gLives = lives;
    gFishDelay = 0;
    irq_restore(state);
}

void VmuLcdShowFish(int delay) {
    int state = irq_disable();

    if (delay == 0) {
        gLives = NULL;
    }
    gFishDelay = delay;
    irq_restore(state);
}

int VmuLcdHold(void) {
    int state = irq_disable();

    gHoldCount++;
    irq_restore(state);
    return 0;
}

void VmuLcdRelease(void) {
    int state = irq_disable();

    gHoldCount--;
    irq_restore(state);
}

static void DrawRows(const uint64_t *rows, int count, int x, int y) {
    int i;

    for (i = 0; i < count; i++) {
        gPicture[y + i] |= x >= 0 ? rows[i] >> x : rows[i] << -x;
    }
}

static void DrawText(const char *const *rows, int x, int y) {
    int i;

    for (; *rows != NULL; rows++, y++) {
        for (i = 0; (*rows)[i] != 0; i++) {
            if ((*rows)[i] == '#') {
                gPicture[y] |= 1ULL << (63 - x - i);
            }
        }
    }
}

static void DrawNumber(int number, int y) {
    if (number >= 10) {
        DrawRows(kVmuDigits[number / 10 % 10], VMU_DIGIT_HEIGHT, TENS_X, y);
    }
    DrawRows(kVmuDigits[number % 10], VMU_DIGIT_HEIGHT, ONES_X, y);
}

static void InvertRow(int y) {
    int i;

    for (i = 0; i < ROW_HEIGHT; i++) {
        gPicture[y + i] = ~gPicture[y + i];
    }
}

/* Whether the row is inverted now. The number can be read all the time. */
static int FlashStep(int *flash) {
    if (*flash == 0) {
        return 0;
    }
    (*flash)--;
    return *flash / FLASH_HALF_PERIOD & 1;
}

static void DrawField(int field, int lives, int fieldInverted, int livesInverted) {
    memset(gPicture, 0, sizeof(gPicture));
    DrawText(kLabel, 0, LABEL_Y);
    DrawNumber(field, 0);
    DrawRows(kVmuIcon[0], VMU_ICON_HEIGHT, 0, ICON_Y);
    DrawText(kTimes, TIMES_X, TIMES_Y);
    DrawNumber(lives, ROW_HEIGHT);
    if (fieldInverted) {
        InvertRow(0);
    }
    if (livesInverted) {
        InvertRow(ROW_HEIGHT);
    }
}

/* Makes a new picture if something changed. */
static void PictureUpdate(void) {
    static int wasFieldInverted, wasLivesInverted;
    volatile VmuLcdState *shown = &gVmuLcdState;
    const short *livesPointer;
    int fishSteps = (WIDTH + kVmuFishWidth + FISH_STEP_PIXELS - 1) / FISH_STEP_PIXELS;
    int step;

    if (gFishDelay != 0 && --gFishDelay == 0) {
        gLives = NULL;
    }
    livesPointer = gLives;
    if (livesPointer != NULL) {
        int lives = *livesPointer < 0 ? 0 : *livesPointer; /* -1 after the last one */
        int field = gFieldNumber;
        int isNew = !shown->isField;
        int fieldInverted, livesInverted;

        if (isNew) {
            gFieldFlash = gLivesFlash = 0;
        } else {
            if (field != shown->field) {
                gFieldFlash = FLASH_BLANKS;
            }
            if (lives != shown->lives) {
                gLivesFlash = FLASH_BLANKS;
            }
        }
        fieldInverted = FlashStep(&gFieldFlash);
        livesInverted = FlashStep(&gLivesFlash);
        if (isNew || field != shown->field || lives != shown->lives || fieldInverted != wasFieldInverted
            || livesInverted != wasLivesInverted) {
            shown->isField = 1;
            shown->field = field;
            shown->lives = lives;
            wasFieldInverted = fieldInverted;
            wasLivesInverted = livesInverted;
            DrawField(field, lives, fieldInverted, livesInverted);
            gVersion++;
        }
        return;
    }
    if (shown->isField || gVersion == 0) { /* comes in from the left */
        shown->isField = 0;
        gFishTimer = 0;
    } else if (++gFishTimer >= fishSteps * FISH_STEP_BLANKS) {
        gFishTimer = 0;
    }
    if (gFishTimer % FISH_STEP_BLANKS == 0) {
        step = gFishTimer / FISH_STEP_BLANKS;
        shown->fishStep = step;
        memset(gPicture, 0, sizeof(gPicture));
        DrawRows(kVmuFish[step % VMU_FISH_FRAMES], VMU_FISH_HEIGHT, step * FISH_STEP_PIXELS - kVmuFishWidth, 0);
        gVersion++;
    }
}

/* Called in the interrupt when the display has answered. */
static void Answered(maple_state_t *state, maple_frame_t *frame) {
    const maple_response_t *response = (const maple_response_t *)frame->recv_buf;
    int time = (int)(timer_us_gettime64() - gFrameStart);

    (void)state;
    if (response->response == MAPLE_RESPONSE_OK) {
        gFrameSlot->version = gFrameVersion;
        gVmuLcdState.sent++;
    } else {
        gFrameSlot->wait = RETRY_BLANKS;
        gVmuLcdState.failed++;
    }
    if (time > gVmuLcdState.transferMax) {
        gVmuLcdState.transferMax = time;
    }
    maple_frame_unlock(frame);
}

/* The VMU stands on its head in the controller: the picture is turned around. */
static void PictureSend(int port, int unit, Slot *slot) {
    uint8_t *dest;
    int x, y, state;

    if (maple_frame_trylock(&gFrame) != 0) {
        return;
    }
    maple_frame_init(&gFrame);
    gFrame.cmd = MAPLE_COMMAND_BWRITE;
    gFrame.dst_port = port;
    gFrame.dst_unit = unit;
    gFrame.length = 2 + WIDTH * HEIGHT / 32;
    gFrame.callback = Answered;
    gFrame.send_buf[0] = MAPLE_FUNC_LCD;
    gFrame.send_buf[1] = 0; /* phase and block */
    dest = (uint8_t *)&gFrame.send_buf[2];
    for (y = HEIGHT - 1; y >= 0; y--) {
        uint64_t row = gPicture[y] >> (64 - WIDTH);

        for (x = 0; x < ROW_BYTES; x++) {
            uint8_t bits = row >> x * 8;

            bits = bits >> 4 | bits << 4;
            bits = (bits >> 2 & 0x33) | (bits & 0x33) << 2;
            *dest++ = (bits >> 1 & 0x55) | (bits & 0x55) << 1;
        }
    }
    gFrameSlot = slot;
    gFrameVersion = gVersion;
    state = irq_disable();
    if (maple_dma_in_progress()) {
        gFrame.state = MAPLE_FRAME_VACANT;
    } else {
        gFrameStart = timer_us_gettime64();
        maple_queue_frame(&gFrame);
        maple_queue_flush();
    }
    irq_restore(state);
}

/* Sends the picture to the next display that has an older one. */
static void DisplaysUpdate(int canSend) {
    int i;

    for (i = 0; i < SLOT_COUNT; i++) {
        int port = i / SLOTS_PER_PORT;
        int unit = 1 + i % SLOTS_PER_PORT;
        const maple_device_t *device = maple_enum_dev(port, unit);

        gSlots[i].isPresent = device != NULL && (device->info.functions & MAPLE_FUNC_LCD) != 0
                              && device->info.function_data[0] == VMU_CLOCK_DATA;
        if (!gSlots[i].isPresent) {
            gSlots[i].version = 0; /* the next one in this slot has no picture */
            gSlots[i].wait = 0;
        } else if (gSlots[i].wait > 0) {
            gSlots[i].wait--;
        }
    }
    if (!canSend || gHoldCount != 0 || maple_dma_in_progress() || gFrame.state != MAPLE_FRAME_VACANT) {
        return;
    }
    for (i = 0; i < SLOT_COUNT; i++) {
        int number = (gNextSlot + i) % SLOT_COUNT;
        Slot *slot = &gSlots[number];

        if (slot->isPresent && slot->wait == 0 && slot->version != gVersion) {
            gNextSlot = number + 1;
            PictureSend(number / SLOTS_PER_PORT, 1 + number % SLOTS_PER_PORT, slot);
            return;
        }
    }
}

void VmuLcdUpdate(int canSend) {
    PictureUpdate();
    DisplaysUpdate(canSend);
}
