/* Decoder for the sound groups of XA tracks. A group has 8 units with 28 samples each, for the left and right side
   in turn: 16 bytes with the filter and shift of each unit (all of them twice), then the samples; byte n of
   each 4 has those of the units 2n and 2n+1. */
#include <math.h>
#include <string.h>
#include "xa_decoder.h"

#define UNIT_COUNT 8
#define UNIT_SAMPLES 28

/* 44100 / 37800 = 7 / 6 */
#define PHASE_COUNT 7
#define PHASE_STEP 6
#define CUTOFF 0.94f /* of half the input rate */

/* Volume of the CD sound: 100 of 127 in the units of SsSetSerialVol, as SoundInit sets it on the original. */
#define XA_VOLUME (100 * 258 / 32768.0f)

static const signed char kFilters[4][2] = {{0, 0}, {60, 0}, {115, -52}, {98, -55}};
static short gFilter[PHASE_COUNT][XA_FILTER_LENGTH];

/* Low-pass filter for the change of the sample rate, a sinc function with a window. */
static void InitFilter(void) {
    float values[XA_FILTER_LENGTH];
    float x, sum;
    int phase, i;

    for (phase = 0; phase < PHASE_COUNT; phase++) {
        sum = 0;
        for (i = 0; i < XA_FILTER_LENGTH; i++) {
            x = (float)M_PI * (i - (XA_FILTER_LENGTH / 2 - 1) - phase / (float)PHASE_COUNT);
            values[i] = x == 0 ? CUTOFF : sinf(x * CUTOFF) / x;
            values[i] *= 0.5f + 0.5f * cosf(x / (XA_FILTER_LENGTH / 2));
            sum += values[i];
        }
        for (i = 0; i < XA_FILTER_LENGTH; i++) {
            gFilter[phase][i] = lrintf(values[i] / sum * XA_VOLUME * 0x8000);
        }
    }
}

void XaDecoderInit(XaDecoder *decoder) {
    memset(decoder, 0, sizeof(*decoder));
    InitFilter();
}

static int Clamp(int sample) {
    return sample > 0x7FFF ? 0x7FFF : sample < -0x8000 ? -0x8000 : sample;
}

static void DecodeUnit(XaDecoder *decoder, const unsigned char *group, int unit, short *samples) {
    int parameter = group[4 + unit];
    int shift = (parameter & 0xF) > 12 ? 9 : parameter & 0xF;
    int factor0 = kFilters[(parameter >> 4) & 3][0];
    int factor1 = kFilters[(parameter >> 4) & 3][1];
    int side = unit & 1;
    int previous = decoder->previous[side];
    int beforePrevious = decoder->beforePrevious[side];
    const unsigned char *data = group + 16 + (unit >> 1);
    int i, sample;

    for (i = 0; i < UNIT_SAMPLES; i++) {
        sample = (short)((data[i * 4] >> (side * 4)) << 12) >> shift;
        sample = Clamp(sample + ((previous * factor0 + beforePrevious * factor1 + 32) >> 6));
        beforePrevious = previous;
        previous = sample;
        samples[i] = sample;
    }
    decoder->previous[side] = previous;
    decoder->beforePrevious[side] = beforePrevious;
}

int XaDecodeGroup(XaDecoder *decoder, const unsigned char *group, short *outputLeft, short *outputRight) {
    const short *filter, *left, *right;
    int unit, i, sumLeft, sumRight, position;
    int phase = decoder->phase;
    int count = 0;

    for (unit = 0; unit < UNIT_COUNT; unit++) {
        DecodeUnit(decoder, group, unit, decoder->history[unit & 1] + XA_FILTER_LENGTH + (unit >> 1) * UNIT_SAMPLES);
    }
    for (position = 0; position < XA_GROUP_SAMPLES;) {
        filter = gFilter[phase];
        left = &decoder->history[0][position];
        right = &decoder->history[1][position];
        sumLeft = sumRight = 0x4000;
        for (i = 0; i < XA_FILTER_LENGTH; i++) {
            sumLeft += left[i] * filter[i];
            sumRight += right[i] * filter[i];
        }
        outputLeft[count] = Clamp(sumLeft >> 15);
        outputRight[count] = Clamp(sumRight >> 15);
        count++;
        phase += PHASE_STEP;
        if (phase >= PHASE_COUNT) {
            phase -= PHASE_COUNT;
            position++;
        }
    }
    decoder->phase = phase;
    memmove(decoder->history[0], decoder->history[0] + XA_GROUP_SAMPLES, XA_FILTER_LENGTH * sizeof(short));
    memmove(decoder->history[1], decoder->history[1] + XA_GROUP_SAMPLES, XA_FILTER_LENGTH * sizeof(short));
    return count;
}
