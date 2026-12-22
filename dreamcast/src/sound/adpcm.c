/* Decoder for the ADPCM format of the instrument banks and sound effects: blocks of 16 bytes with 28 samples.
   Byte 0 = filter and shift, byte 1 = flags, then the 4 bit samples. */
#include "adpcm.h"

#define FLAG_END 1
#define FLAG_REPEAT 2 /* with FLAG_END: go on at the start of the loop */
#define FLAG_LOOP_START 4

/* see AdpcmDecode; the banks of the game need up to 1680 */
#define EXTENSION_MAX 2048

static const signed char kFilters[5][2] = {{0, 0}, {60, 0}, {115, -52}, {98, -55}, {122, -60}};

typedef struct {
    int previous;
    int beforePrevious;
} DecoderState;

int AdpcmMaxSamples(int size) {
    return size / ADPCM_BLOCK_SIZE * ADPCM_BLOCK_SAMPLES + EXTENSION_MAX + 1;
}

static void DecodeBlock(const unsigned char *block, DecoderState *state, short *samples) {
    int filter = block[0] >> 4;
    int shift = block[0] & 0xF;
    int factor0 = kFilters[filter > 4 ? 4 : filter][0];
    int factor1 = kFilters[filter > 4 ? 4 : filter][1];
    int previous = state->previous;
    int beforePrevious = state->beforePrevious;
    int i, sample;

    if (shift > 12) {
        shift = 9;
    }
    for (i = 0; i < ADPCM_BLOCK_SAMPLES; i++) {
        sample = block[2 + i / 2] >> ((i & 1) * 4);
        sample = (short)(sample << 12) >> shift;
        sample += (previous * factor0 + beforePrevious * factor1 + 32) >> 6;
        if (sample > 0x7FFF) {
            sample = 0x7FFF;
        } else if (sample < -0x8000) {
            sample = -0x8000;
        }
        beforePrevious = previous;
        previous = sample;
        samples[i] = sample;
    }
    state->previous = previous;
    state->beforePrevious = beforePrevious;
}

/* The original hardware interpolates between 4 samples with a curve that takes away treble, the AICA linearly
   between 2. This filter makes up for the difference (within 0.5 dB up to 0.4 of the sample rate). behind: the
   sample that follows the last one. */
static void FilterLikeInterpolation(short *samples, int count, int behind) {
    int previous = 0;
    int current = samples[0];
    int next, i;

    for (i = 0; i < count; i++) {
        next = i + 1 < count ? samples[i + 1] : behind;
        samples[i] = (current * 422 + (previous + next) * 45 + 256) >> 9;
        previous = current;
        current = next;
    }
}

/* The decoder does not start again from 0 when a loop repeats, so the second pass begins with other samples than
   the first one, until the difference has died away. The loop is moved to behind this place, by adding the
   beginning of the second pass at the end. One more sample is written behind the end, for the interpolation. */
void AdpcmDecode(const unsigned char *data, int size, short *samples, AdpcmInfo *info) {
    DecoderState state = {0, 0};
    int blocks = size / ADPCM_BLOCK_SIZE;
    int loopBlock = 0;
    int flags = 0;
    int block, i, loopStart, loopLength, extension;
    short second[ADPCM_BLOCK_SAMPLES];

    for (block = 0; block < blocks && !(flags & FLAG_END); block++) {
        flags = data[block * ADPCM_BLOCK_SIZE + 1];
        if (flags & FLAG_LOOP_START) {
            loopBlock = block;
        }
        DecodeBlock(data + block * ADPCM_BLOCK_SIZE, &state, samples + block * ADPCM_BLOCK_SAMPLES);
    }
    info->length = block * ADPCM_BLOCK_SAMPLES;
    info->loopStart = -1;
    samples[info->length] = 0;
    if ((flags & (FLAG_END | FLAG_REPEAT)) != (FLAG_END | FLAG_REPEAT)) {
        FilterLikeInterpolation(samples, info->length, 0);
        return;
    }

    loopStart = loopBlock * ADPCM_BLOCK_SAMPLES;
    loopLength = info->length - loopStart;
    extension = 0;
    for (block = 0; block * ADPCM_BLOCK_SAMPLES < loopLength && (block + 1) * ADPCM_BLOCK_SAMPLES <= EXTENSION_MAX;
         block++) {
        DecodeBlock(data + (loopBlock + block) * ADPCM_BLOCK_SIZE, &state, second);
        for (i = 0; i < ADPCM_BLOCK_SAMPLES; i++) {
            samples[info->length + block * ADPCM_BLOCK_SAMPLES + i] = second[i];
            if (second[i] != samples[loopStart + block * ADPCM_BLOCK_SAMPLES + i]) {
                extension = block * ADPCM_BLOCK_SAMPLES + i + 2; /* 1 more for the filter, which looks back */
            }
        }
    }
    if (extension > loopLength) {
        extension = loopLength;
    }
    info->loopStart = loopStart + extension;
    info->length += extension;
    FilterLikeInterpolation(samples, info->length, samples[info->loopStart]);
    samples[info->length] = samples[info->loopStart];
}
