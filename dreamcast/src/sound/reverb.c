/* Reverb of the music on the DSP of the AICA.

   It has the same structure and values as the reverb of the PlayStation: for each side a low-pass filter, two
   reflections (from the same and from the opposite side, each one a recursive low-pass filter), four echoes of
   them, and two all-pass filters. The original works at 22050 Hz. Here the program runs at 44100 Hz with all
   delays twice as long in samples, so the result is the same up to 11 kHz, and the low-pass filter removes the
   mirrored part above.

   The DSP goes through its program once for each sample. A step can multiply and add (X * coefficient + B, the
   sum is available in the next step), store that sum of the step before, and, if its number is odd, access the
   sound memory. A value that was read can be taken over 2 steps later. Addresses in both memories move by one for
   each sample, so a value is found later at a higher offset. */
#include <math.h>
#include <string.h>
#include <dc/sound/sound.h>
#include <dc/spu.h>
#include "aica_regs.h"
#include "reverb.h"

#define RING_WORDS 0x10000
#define RING_ALIGN 0x800 /* bytes */
#define RING_SIZE_64K 3  /* in AICA_RING_BUFFER */

#define STEP_COUNT 128
#define COEF_ONE 4096

/* Bits of the 4 program words of a step.
   Word 0 and 1 select X, word 2 what is added to the product. */
#define FROM_TEMP(offset) ((offset) << 9)
#define TO_TEMP(offset) (0x100 | (offset) << 1)
#define FROM_INPUT(number) (0x8000 | (number) << 7) /* word 1: 0-31 values from the memory, 32-47 the mixers */
#define USE_COEF 0x2000
#define TAKE_READ(number) (0x40 | (number) << 1)
#define MEMORY_WRITE 0x4000                   /* word 2 */
#define MEMORY_READ 0x2000
#define TO_OUTPUT(number) (0x1000 | (number) << 8)
#define ADD_NOTHING 2
#define ADD_SUM 1
#define MEMORY_ADDRESS(number) ((number) << 9) /* word 3 */

/* offsets in the temporary memory */
#define TEMP_INPUT(side) ((side) * FIR_LENGTH)
#define TEMP_REFLECTION(number) (66 + (number) * 3)
#define TEMP_ALLPASS(number) (78 + (number))
#define TEMP_FILTERED(side) (80 + (side))

#define FIR_LENGTH 33
#define FIR_TAPS 17

/* mixers: voices in the middle, then 3 for more on the left and 3 for more on the right */
#define PAN_CLASSES 3
#define MIXER(number) (32 + (number))
#define SEND_LEVEL 12 /* 9 dB below the maximum */
#define SEND_GAIN 0.3548f

/* values read from the sound memory, for each side */
enum { READ_SAME, READ_DIFFERENT, READ_ECHO, READ_ALLPASS = READ_ECHO + 4, READ_COUNT = READ_ALLPASS + 2 };
/* and written ones */
enum { WRITE_SAME, WRITE_DIFFERENT, WRITE_ALLPASS, WRITE_COUNT = WRITE_ALLPASS + 2 };

/* Values of a reverb type. Factors: 0x8000 = 1. Delay lines: places in a memory that moves on, in 4 samples of
   22050 Hz; index 0 = left. */
typedef struct {
    unsigned short allpassDelay[2];
    short reflectionFilter;
    short echo[4];
    short wall;
    short allpass[2];
    unsigned short samePlace[2];
    unsigned short echoPlace12[2][2]; /* [echo][side] */
    unsigned short sameSource[2];
    unsigned short differentPlace[2];
    unsigned short echoPlace34[2][2];
    unsigned short differentSource[2]; /* [side it comes from] */
    unsigned short allpassPlace[2][2]; /* [filter][side] */
} ReverbValues;

typedef struct {
    unsigned short program[STEP_COUNT][4];
    short coef[STEP_COUNT];
    unsigned short addresses[64];
    int step;
} Program;

/* the two types that the songs use, SS_REV_TYPE_STUDIO_C and SS_REV_TYPE_HALL */
static const ReverbValues kReverbValues[2] = {
    {{0x0E3, 0x0A9}, 0x6F60, {0x4FA8, 0xBCE0 - 0x10000, 0x4510, 0xBEF0 - 0x10000}, 0xA680 - 0x10000,
     {0x5680, 0x52C0}, {0xDFB, 0xB58}, {{0xD09, 0xA3C}, {0xBD9, 0x973}}, {0xB59, 0x8DA}, {0x8D9, 0x5E9},
     {{0x7EC, 0x4B0}, {0x6EF, 0x3D2}}, {0x5EA, 0x31D}, {{0x31C, 0x238}, {0x154, 0x0AA}}},
    {{0x1A5, 0x139}, 0x6000, {0x5000, 0x4C00, 0xB800 - 0x10000, 0xBC00 - 0x10000}, 0xC000 - 0x10000,
     {0x6000, 0x5C00}, {0x15BA, 0x11BB}, {{0x14C2, 0x10BD}, {0x11BC, 0xDC1}}, {0x11C0, 0xDC3}, {0xDC0, 0x9C1},
     {{0xBC4, 0x7C1}, {0xA00, 0x6CD}}, {0x9C2, 0x5C1}, {{0x5C0, 0x41A}, {0x274, 0x13A}}},
};

/* half of the low-pass filter: the middle, then every second value; the ones between are 0 */
static const short kFir[1 + FIR_TAPS / 2] = {2048, 1281, -370, 167, -77, 33, -13, 4, -1};

/* volume of the other side for the pan classes, PAN_CLASSES of them */
static const float kPanGains[PAN_CLASSES] = {0.708f, 0.4f, 0};

static float gLastAllpass; /* factor of the last filter, needed for the volume */
static int gOutputSteps[2];

static void SetCoef(int step, float value) {
    int coef = lrintf(value * COEF_ONE);

    if (coef > COEF_ONE - 1) {
        coef = COEF_ONE - 1;
    }
    g2_lock_scoped();
    AicaWrite(AICA_DSP_COEF + step * 4, (coef << 3) & 0xFFFF);
}

/* Adds a step that multiplies: input word 0 or word 1 bits, factor, and what to add. */
static void Multiply(Program *p, unsigned int temp, unsigned int input, float factor, int add) {
    int coef = lrintf(factor * COEF_ONE);

    p->program[p->step][0] |= temp;
    p->program[p->step][1] |= input | USE_COEF;
    p->program[p->step][2] |= add;
    p->coef[p->step] = coef > COEF_ONE - 1 ? COEF_ONE - 1 : coef;
    p->step++;
}

/* Stores the sum of the step before in the temporary memory; belongs to the step that is added next. */
static void StoreTemp(Program *p, int offset) {
    p->program[p->step][0] |= TO_TEMP(offset);
}

static void StoreMemory(Program *p, int address) {
    p->program[p->step][2] |= MEMORY_WRITE;
    p->program[p->step][3] |= MEMORY_ADDRESS(address);
}

static int ReadNumber(int side, int value) {
    return side * READ_COUNT + value;
}

static int WriteNumber(int side, int value) {
    return 2 * READ_COUNT + side * WRITE_COUNT + value;
}

static void SetAddress(Program *p, int number, int place) {
    p->addresses[number] = -place * 8; /* 4 samples, twice the rate; the direction is the opposite one */
}

/* The memory is read in the odd steps from 1 on, while the filters run that do not need it. */
static void BuildReads(Program *p, const ReverbValues *values) {
    int side, i, number, step;

    for (side = 0; side < 2; side++) {
        SetAddress(p, ReadNumber(side, READ_SAME), values->sameSource[side]);
        SetAddress(p, ReadNumber(side, READ_DIFFERENT), values->differentSource[side ^ 1]);
        for (i = 0; i < 2; i++) {
            SetAddress(p, ReadNumber(side, READ_ECHO + i), values->echoPlace12[i][side]);
            SetAddress(p, ReadNumber(side, READ_ECHO + 2 + i), values->echoPlace34[i][side]);
            SetAddress(p, ReadNumber(side, READ_ALLPASS + i),
                       values->allpassPlace[i][side] - values->allpassDelay[i]);
            SetAddress(p, WriteNumber(side, WRITE_ALLPASS + i), values->allpassPlace[i][side]);
        }
        SetAddress(p, WriteNumber(side, WRITE_SAME), values->samePlace[side]);
        SetAddress(p, WriteNumber(side, WRITE_DIFFERENT), values->differentPlace[side]);
    }
    for (number = 0; number < 2 * READ_COUNT; number++) {
        step = 1 + number * 2;
        p->program[step][2] |= MEMORY_READ;
        p->program[step][3] |= MEMORY_ADDRESS(number);
        p->program[step + 2][1] |= TAKE_READ(number);
    }
}

static void BuildProgram(Program *p, const ReverbValues *values) {
    float one = 1.0f / 0x8000;
    float filter = values->reflectionFilter * one;
    float wall = values->wall * one;
    int side, i, tap, temp;

    memset(p, 0, sizeof(*p));
    BuildReads(p, values);

    /* mixers; the original inverts the input too */
    for (side = 0; side < 2; side++) {
        Multiply(p, 0, FROM_INPUT(MIXER(0)), -1, ADD_NOTHING);
        for (i = 0; i < PAN_CLASSES; i++) {
            Multiply(p, 0, FROM_INPUT(MIXER(1 + side * PAN_CLASSES + i)), -1, ADD_SUM);
            if (kPanGains[i] != 0) {
                Multiply(p, 0, FROM_INPUT(MIXER(1 + (side ^ 1) * PAN_CLASSES + i)), -kPanGains[i], ADD_SUM);
            }
        }
        StoreTemp(p, TEMP_INPUT(side));
    }

    /* low-pass filter */
    for (side = 0; side < 2; side++) {
        for (i = 0; i < FIR_TAPS; i++) {
            tap = i - FIR_TAPS / 2; /* the middle one is at offset 16, the others at the odd offsets */
            temp = tap == 0 ? 16 : tap < 0 ? 17 + tap * 2 : 15 + tap * 2;
            Multiply(p, FROM_TEMP(TEMP_INPUT(side) + temp), 0, kFir[tap < 0 ? -tap : tap] / (float)COEF_ONE,
                     i == 0 ? ADD_NOTHING : ADD_SUM);
        }
        StoreTemp(p, TEMP_FILTERED(side));
    }

    /* reflections: y = (x + wall * source - y[-1]) * filter + y[-1], [-1] is 2 samples here */
    for (i = 0; i < 4; i++) {
        side = i >> 1;
        temp = TEMP_REFLECTION(i);
        Multiply(p, FROM_TEMP(TEMP_FILTERED(side)), 0, filter, ADD_NOTHING);
        Multiply(p, 0, FROM_INPUT(ReadNumber(side, READ_SAME + (i & 1))), wall * filter, ADD_SUM);
        Multiply(p, FROM_TEMP(temp + 2), 0, 1 - filter, ADD_SUM);
        StoreTemp(p, temp);
        StoreMemory(p, WriteNumber(side, WRITE_SAME + (i & 1)));
        p->step++; /* the next result must come in an odd step too */
    }

    for (side = 0; side < 2; side++) {
        for (i = 0; i < 4; i++) {
            Multiply(p, 0, FROM_INPUT(ReadNumber(side, READ_ECHO + i)), values->echo[i] * one,
                     i == 0 ? ADD_NOTHING : ADD_SUM);
        }
        /* all-pass filters: v = x - factor * old, y = v * factor + old, v is stored */
        Multiply(p, 0, FROM_INPUT(ReadNumber(side, READ_ALLPASS)), -values->allpass[0] * one, ADD_SUM);
        StoreTemp(p, TEMP_ALLPASS(0));
        StoreMemory(p, WriteNumber(side, WRITE_ALLPASS));
        p->step++;
        Multiply(p, 0, FROM_INPUT(ReadNumber(side, READ_ALLPASS)), 1, ADD_NOTHING);
        Multiply(p, 0, FROM_INPUT(ReadNumber(side, READ_ALLPASS + 1)), -values->allpass[1] * one, ADD_SUM);
        Multiply(p, FROM_TEMP(TEMP_ALLPASS(0)), 0, values->allpass[0] * one, ADD_SUM);
        StoreTemp(p, TEMP_ALLPASS(1));
        StoreMemory(p, WriteNumber(side, WRITE_ALLPASS + 1));
        p->step++;
        /* the last one is multiplied by the volume, see ReverbSetVolume */
        gOutputSteps[side] = p->step;
        Multiply(p, 0, FROM_INPUT(ReadNumber(side, READ_ALLPASS + 1)), 0, ADD_NOTHING);
        Multiply(p, FROM_TEMP(TEMP_ALLPASS(1)), 0, 0, ADD_SUM);
        p->program[p->step][2] |= TO_OUTPUT(side);
    }
    gLastAllpass = values->allpass[1] * one;
}

/* Reserves the memory of the delay lines and sets up the outputs of the DSP. */
void ReverbInit(void) {
    unsigned int ring = snd_mem_malloc(RING_WORDS * 2 + RING_ALIGN);

    ring = (ring + RING_ALIGN - 1) & ~(RING_ALIGN - 1);
    spu_memset_sq(ring, 0, RING_WORDS * 2);
    g2_lock_scoped();
    AicaWrite(AICA_RING_BUFFER, RING_SIZE_64K << 13 | ring / RING_ALIGN);
    AicaWrite(AICA_DSP_RETURN, 0xF1F);     /* full volume, left */
    AicaWrite(AICA_DSP_RETURN + 4, 0xF0F); /* right */
}

/* The volume should be 0: the delay lines still have the sound of the last type. */
void ReverbSetType(ReverbType type) {
    Program p;
    int i, j;

    BuildProgram(&p, &kReverbValues[type]);
    for (i = 0; i < STEP_COUNT; i++) {
        g2_lock_scoped();
        AicaWrite(AICA_DSP_COEF + i * 4, (p.coef[i] << 3) & 0xFFFF);
        for (j = 0; j < 4; j++) {
            AicaWrite(AICA_DSP_PROGRAM + (i * 4 + j) * 4, p.program[i][j]);
        }
    }
    for (i = 0; i < 2 * (READ_COUNT + WRITE_COUNT); i++) {
        g2_lock_scoped();
        AicaWrite(AICA_DSP_ADDRESS + i * 4, p.addresses[i]);
    }
}

/* Volume 0 - 0x7FFF. Up to 0.35 of that, more does not fit into the factors; the songs use 0.32. */
void ReverbSetVolume(int volume) {
    float gain = volume / (0x8000 * SEND_GAIN);
    int side;

    for (side = 0; side < 2; side++) {
        SetCoef(gOutputSteps[side], gain);
        SetCoef(gOutputSteps[side] + 1, gain * gLastAllpass);
    }
}

/* The volume of a voice is the same as for its direct sound; the DSP makes the difference between the sides from
   the mixer that the voice uses. */
unsigned int ReverbSend(unsigned int directSend) {
    int pan = directSend & 0xF; /* the quieter side, in steps of 3 dB */
    int panClass = pan < 2 ? pan : pan < 5 ? 2 : 3;

    if (panClass != 0 && !(directSend & 0x10)) {
        panClass += PAN_CLASSES;
    }
    return SEND_LEVEL << 4 | panClass;
}
