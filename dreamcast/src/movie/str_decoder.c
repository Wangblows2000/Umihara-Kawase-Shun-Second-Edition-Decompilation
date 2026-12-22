/* Decoder for the pictures of the .STR movies. It does the work of DecDCTvlc (bitstream, version 2) and of the MDEC
   (dequantization, inverse DCT). The result is YUV 4:2:2 for a texture instead of RGB: the PVR converts the colors
   while it draws.

   The two factors of the PVR matrix are a bit smaller than those of the MDEC (1.375 and 1.71875 instead of 1.402 and
   1.772). The color blocks are scaled up by the difference, which costs nothing in the dequantization. */
#include "str_decoder.h"

#define BLOCK_SIZE 64
#define MATRIX_CR 0 /* index of gStrQuant */
#define MATRIX_CB 1
#define MATRIX_Y 2

#define CR_GAIN (1.402f / 1.375f)
#define CB_GAIN (1.772f / 1.71875f)

/* AC code: number of bits with the sign, zeros in front of the coefficient, its value */
typedef struct {
    short level;       /* 0: escape */
    unsigned char run; /* AC_RUN_END: end of the block */
    unsigned char length;
} AcCode;

#define AC_RUN_END BLOCK_SIZE
#define AC_ESCAPE_LENGTH 6

/* one coefficient in the order of the bitstream; 16 bytes for a fast access */
typedef struct {
    int quantizer;
    float scale; /* with the factors that the fast inverse DCT leaves out */
    int position;
    int rowBit;
} QuantEntry;

typedef struct {
    const unsigned short *src;
    unsigned int bits; /* next bits at the top */
    int count;         /* valid ones, at least 17 after a refill: enough for the longest code */
} BitReader;

/* Codes up to 9 bits are in the first table. The longer ones start with 6 zeros and are in the second one, which has
   the 11 bits behind them as index. The original needs one table of 64 KB: more than the data cache of the SH-4. */
static AcCode gStrShortCodes[1 << 9];
static AcCode gStrLongCodes[1 << 11];
static QuantEntry gStrQuant[3][BLOCK_SIZE];
static int gStrQuantScale; /* the one that gStrQuant is made for */

static const unsigned char kZigZag[BLOCK_SIZE] = {
    0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,  12, 19, 26, 33, 40, 48,
    41, 34, 27, 20, 13, 6,  7,  14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23,
    30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63,
};

/* the matrix of MPEG-1 with 2 instead of 8 for the DC value, in zigzag order; the same for brightness and color */
static const unsigned char kQuantMatrix[BLOCK_SIZE] = {
    2,  16, 16, 19, 16, 19, 22, 22, 22, 22, 22, 22, 26, 24, 26, 27, 27, 27, 26, 26, 26, 26,
    27, 27, 27, 29, 29, 29, 34, 34, 34, 29, 29, 29, 27, 27, 29, 29, 32, 32, 34, 34, 37, 38,
    37, 35, 35, 34, 35, 38, 38, 40, 40, 40, 48, 48, 46, 46, 56, 56, 58, 69, 69, 83,
};

/* cos(k * pi / 16) * sqrt(2), 1 for k = 0 */
static const float kDctScale[8] = {
    1.0f, 1.387039845f, 1.306562965f, 1.175875602f, 1.0f, 0.785694958f, 0.541196100f, 0.275899379f,
};

/* The AC codes of MPEG-1 without the sign bit, for each run the levels from 1 on: {bits, length} */
static const struct {
    unsigned char run;
    unsigned char level;
    unsigned char bits;
    unsigned char length;
} kAcCodes[] = {
    {0, 1, 0x03, 2},   {0, 2, 0x04, 4},   {0, 3, 0x05, 5},   {0, 4, 0x06, 7},   {0, 5, 0x26, 8},   {0, 6, 0x21, 8},
    {0, 7, 0x0A, 10},  {0, 8, 0x1D, 12},  {0, 9, 0x18, 12},  {0, 10, 0x13, 12}, {0, 11, 0x10, 12}, {0, 12, 0x1A, 13},
    {0, 13, 0x19, 13}, {0, 14, 0x18, 13}, {0, 15, 0x17, 13}, {0, 16, 0x1F, 14}, {0, 17, 0x1E, 14}, {0, 18, 0x1D, 14},
    {0, 19, 0x1C, 14}, {0, 20, 0x1B, 14}, {0, 21, 0x1A, 14}, {0, 22, 0x19, 14}, {0, 23, 0x18, 14}, {0, 24, 0x17, 14},
    {0, 25, 0x16, 14}, {0, 26, 0x15, 14}, {0, 27, 0x14, 14}, {0, 28, 0x13, 14}, {0, 29, 0x12, 14}, {0, 30, 0x11, 14},
    {0, 31, 0x10, 14}, {0, 32, 0x18, 15}, {0, 33, 0x17, 15}, {0, 34, 0x16, 15}, {0, 35, 0x15, 15}, {0, 36, 0x14, 15},
    {0, 37, 0x13, 15}, {0, 38, 0x12, 15}, {0, 39, 0x11, 15}, {0, 40, 0x10, 15}, {1, 1, 0x03, 3},   {1, 2, 0x06, 6},
    {1, 3, 0x25, 8},   {1, 4, 0x0C, 10},  {1, 5, 0x1B, 12},  {1, 6, 0x16, 13},  {1, 7, 0x15, 13},  {1, 8, 0x1F, 15},
    {1, 9, 0x1E, 15},  {1, 10, 0x1D, 15}, {1, 11, 0x1C, 15}, {1, 12, 0x1B, 15}, {1, 13, 0x1A, 15}, {1, 14, 0x19, 15},
    {1, 15, 0x13, 16}, {1, 16, 0x12, 16}, {1, 17, 0x11, 16}, {1, 18, 0x10, 16}, {2, 1, 0x05, 4},   {2, 2, 0x04, 7},
    {2, 3, 0x0B, 10},  {2, 4, 0x14, 12},  {2, 5, 0x14, 13},  {3, 1, 0x07, 5},   {3, 2, 0x24, 8},   {3, 3, 0x1C, 12},
    {3, 4, 0x13, 13},  {4, 1, 0x06, 5},   {4, 2, 0x0F, 10},  {4, 3, 0x12, 12},  {5, 1, 0x07, 6},   {5, 2, 0x09, 10},
    {5, 3, 0x12, 13},  {6, 1, 0x05, 6},   {6, 2, 0x1E, 12},  {6, 3, 0x14, 16},  {7, 1, 0x04, 6},   {7, 2, 0x15, 12},
    {8, 1, 0x07, 7},   {8, 2, 0x11, 12},  {9, 1, 0x05, 7},   {9, 2, 0x11, 13},  {10, 1, 0x27, 8},  {10, 2, 0x10, 13},
    {11, 1, 0x23, 8},  {11, 2, 0x1A, 16}, {12, 1, 0x22, 8},  {12, 2, 0x19, 16}, {13, 1, 0x20, 8},  {13, 2, 0x18, 16},
    {14, 1, 0x0E, 10}, {14, 2, 0x17, 16}, {15, 1, 0x0D, 10}, {15, 2, 0x16, 16}, {16, 1, 0x08, 10}, {16, 2, 0x15, 16},
    {17, 1, 0x1F, 12}, {18, 1, 0x1A, 12}, {19, 1, 0x19, 12}, {20, 1, 0x17, 12}, {21, 1, 0x16, 12}, {22, 1, 0x1F, 13},
    {23, 1, 0x1E, 13}, {24, 1, 0x1D, 13}, {25, 1, 0x1C, 13}, {26, 1, 0x1B, 13}, {27, 1, 0x1F, 16}, {28, 1, 0x1E, 16},
    {29, 1, 0x1D, 16}, {30, 1, 0x1C, 16}, {31, 1, 0x1B, 16},
};
#define AC_CODE_COUNT (sizeof(kAcCodes) / sizeof(kAcCodes[0]))

/* Enters a code of length bits (sign included) at all indices that start with it. */
static void StrAddCode(unsigned int bits, int length, int run, int level) {
    AcCode *code;
    int indexLength;
    int i;

    if (length <= 9) {
        code = gStrShortCodes;
        indexLength = 9;
    } else {
        code = gStrLongCodes;
        indexLength = 17;
    }
    code += bits << (indexLength - length);
    for (i = 0; i < 1 << (indexLength - length); i++) {
        code[i].level = level;
        code[i].run = run;
        code[i].length = length;
    }
}

void StrDecoderInit(void) {
    unsigned int i;

    /* the bit patterns that are no code end the block, so that a damaged picture does no harm */
    for (i = 0; i < 1 << 9; i++) {
        gStrShortCodes[i].run = AC_RUN_END;
    }
    for (i = 0; i < 1 << 11; i++) {
        gStrLongCodes[i].run = AC_RUN_END;
        gStrLongCodes[i].length = 17;
    }
    for (i = 0; i < AC_CODE_COUNT; i++) {
        StrAddCode(kAcCodes[i].bits << 1, kAcCodes[i].length + 1, kAcCodes[i].run, kAcCodes[i].level);
        StrAddCode(kAcCodes[i].bits << 1 | 1, kAcCodes[i].length + 1, kAcCodes[i].run, -kAcCodes[i].level);
    }
    StrAddCode(2, 2, AC_RUN_END, 0);
    StrAddCode(1, AC_ESCAPE_LENGTH, 0, 0);
    gStrQuantScale = -1;
}

/* Tables for the quantizer of a picture. The DC value does not use it. */
static void StrSetQuantScale(int quantScale) {
    static const float gains[3] = {CR_GAIN, CB_GAIN, 1.0f};
    QuantEntry *entry;
    int position;
    int matrix;
    int i;

    for (matrix = 0; matrix < 3; matrix++) {
        for (i = 0; i < BLOCK_SIZE; i++) {
            position = kZigZag[i];
            entry = &gStrQuant[matrix][i];
            entry->position = position;
            entry->rowBit = 1 << (position >> 3);
            entry->quantizer = i == 0 ? kQuantMatrix[0] : kQuantMatrix[i] * quantScale;
            /* 1/8 from the transformation, 1/2 because the coefficients are doubled */
            entry->scale = kDctScale[position >> 3] * kDctScale[position & 7] * gains[matrix] * (1.0f / 16.0f);
        }
    }
    gStrQuantScale = quantScale;
}

static inline void BitRefill(BitReader *reader) {
    if (reader->count <= 16) {
        reader->bits |= (unsigned int)*reader->src++ << (16 - reader->count);
        reader->count += 16;
    }
}

static inline void BitDrop(BitReader *reader, int length) {
    reader->bits <<= length;
    reader->count -= length;
}

/* The MDEC moves each coefficient that is not 0 by half a unit towards 0. Doubled, the result is an integer. */
static inline float StrDequantize(int value, float scale, int level) {
    return (float)(value * 2 - ((level >> 31) | 1)) * scale;
}

/* Reads one block into *block, which has to be all 0. Returns the rows with coefficients as bits, 0 if there is only
   the DC value. */
static int StrReadBlock(BitReader *reader, const QuantEntry *quant, float *block) {
    BitReader bits = *reader; /* a copy: its fields can stay in registers */
    const QuantEntry *entry;
    const AcCode *code;
    int rows = 0;
    int level;
    int index = 0;

    level = (int)bits.bits >> 22;
    BitDrop(&bits, 10);
    BitRefill(&bits);
    if (level != 0) {
        block[0] = StrDequantize(level * quant[0].quantizer, quant[0].scale, level);
    }
    for (;;) {
        code = &gStrShortCodes[bits.bits >> 23];
        if (bits.bits >> 26 == 0) {
            code = &gStrLongCodes[bits.bits >> 15];
        }
        index += code->run + 1;
        level = code->level;
        BitDrop(&bits, code->length);
        BitRefill(&bits);
        if (index >= BLOCK_SIZE) {
            break;
        }
        if (level == 0) { /* escape: 6 bits run, 10 bits level */
            index += bits.bits >> 26;
            level = (int)(bits.bits << 6) >> 22;
            BitDrop(&bits, 16);
            BitRefill(&bits);
            if (index >= BLOCK_SIZE) {
                break;
            }
            if (level == 0) {
                continue;
            }
        }
        entry = &quant[index];
        block[entry->position] = StrDequantize((level * entry->quantizer) >> 3, entry->scale, level);
        rows |= entry->rowBit;
    }
    *reader = bits;
    return rows;
}

/* Inverse DCT of 8 values after Arai, Agui and Nakajima, with the factors kDctScale in the coefficients */
#define IDCT_1D(in, step, OUT)                                                                                         \
    {                                                                                                                  \
        float sum04 = (in)[0] + (in)[4 * (step)];                                                                      \
        float diff04 = (in)[0] - (in)[4 * (step)];                                                                     \
        float sum26 = (in)[2 * (step)] + (in)[6 * (step)];                                                             \
        float rot26 = ((in)[2 * (step)] - (in)[6 * (step)]) * 1.414213562f - sum26;                                    \
        float even0 = sum04 + sum26;                                                                                   \
        float even3 = sum04 - sum26;                                                                                   \
        float even1 = diff04 + rot26;                                                                                  \
        float even2 = diff04 - rot26;                                                                                  \
        float sum53 = (in)[5 * (step)] + (in)[3 * (step)];                                                             \
        float diff53 = (in)[5 * (step)] - (in)[3 * (step)];                                                            \
        float sum17 = (in)[1 * (step)] + (in)[7 * (step)];                                                             \
        float diff17 = (in)[1 * (step)] - (in)[7 * (step)];                                                            \
        float rot = (diff53 + diff17) * 1.847759065f;                                                                  \
        float odd0 = sum17 + sum53;                                                                                    \
        float odd1 = rot - diff53 * 2.613125930f - odd0;                                                               \
        float odd2 = (sum17 - sum53) * 1.414213562f - odd1;                                                            \
        float odd3 = rot - diff17 * 1.082392200f - odd2;                                                               \
        OUT(0, even0 + odd0);                                                                                          \
        OUT(7, even0 - odd0);                                                                                          \
        OUT(1, even1 + odd1);                                                                                          \
        OUT(6, even1 - odd1);                                                                                          \
        OUT(2, even2 + odd2);                                                                                          \
        OUT(5, even2 - odd2);                                                                                          \
        OUT(3, even3 + odd3);                                                                                          \
        OUT(4, even3 - odd3);                                                                                          \
    }

static inline int StrClampPixel(int value) {
    if ((unsigned int)value > 255) {
        value = value < 0 ? 0 : 255;
    }
    return value;
}

/* Transforms a block to 8 x 8 bytes, stepX and stepY apart, and clears it for the next one. */
static inline void StrTransformBlock(float *block, int rows, unsigned char *dst, int stepX, int stepY) {
    float *line;
    int value;
    int i;

    block[0] += 128.5f; /* 0.5: the conversion to an integer cuts */
    if (rows == 0) {
        value = StrClampPixel((int)block[0]);
        block[0] = 0.0f;
        for (i = 0; i < 8; i++) {
            dst[0] = value;
            dst[stepX] = value;
            dst[stepX * 2] = value;
            dst[stepX * 3] = value;
            dst[stepX * 4] = value;
            dst[stepX * 5] = value;
            dst[stepX * 6] = value;
            dst[stepX * 7] = value;
            dst += stepY;
        }
        return;
    }
    rows |= 1;
    for (line = block; rows != 0; line += 8, rows >>= 1) {
        if (rows & 1) {
#define STORE_LINE(n, value) line[n] = value
            IDCT_1D(line, 1, STORE_LINE)
        }
    }
    for (i = 0; i < 8; i++) {
        unsigned char *out = dst;
        float pixels[8];

        line = &block[i];
#define STORE_PIXEL(n, value) pixels[n] = value
        IDCT_1D(line, 8, STORE_PIXEL)
#define PUT_PIXEL(n)                                                                                                   \
    line[n * 8] = 0.0f;                                                                                                \
    *out = StrClampPixel((int)pixels[n]);                                                                              \
    out += stepY;
        PUT_PIXEL(0)
        PUT_PIXEL(1)
        PUT_PIXEL(2)
        PUT_PIXEL(3)
        PUT_PIXEL(4)
        PUT_PIXEL(5)
        PUT_PIXEL(6)
        PUT_PIXEL(7)
        dst += stepX;
    }
}

/* Color values belong to 2 x 2 pixels; 4:2:2 has them in every line. */
static void StrDoubleLines(unsigned char *dst, int stride) {
    unsigned int *line;
    unsigned int *next;
    int x;
    int y;

    for (y = 0; y < STR_MACROBLOCK / 2; y++) {
        line = (unsigned int *)dst;
        next = (unsigned int *)(dst + stride);
        for (x = 0; x < STR_MACROBLOCK / 2; x++) {
            next[x] = line[x] & 0x00FF00FF;
        }
        dst += stride * 2;
    }
}

/* The macroblocks stand in columns: from the top to the bottom, then from the left to the right. */
void StrDecodePicture(const unsigned short *frame, int width, int height, unsigned char *picture) {
    float block[BLOCK_SIZE] __attribute__((aligned(32))) = {0};
    BitReader reader;
    unsigned char *dst;
    int stride = width * 2;
    int rows;
    int x;
    int y;
    int i;

    if (frame[2] != gStrQuantScale) {
        StrSetQuantScale(frame[2]);
    }
    reader.bits = (unsigned int)frame[4] << 16 | frame[5];
    reader.count = 32;
    reader.src = &frame[6];
    for (x = 0; x < width; x += STR_MACROBLOCK) {
        for (y = 0; y < height; y += STR_MACROBLOCK) {
            dst = picture + y * stride + x * 2;
            rows = StrReadBlock(&reader, gStrQuant[MATRIX_CR], block);
            StrTransformBlock(block, rows, dst + 2, 4, stride * 2);
            rows = StrReadBlock(&reader, gStrQuant[MATRIX_CB], block);
            StrTransformBlock(block, rows, dst, 4, stride * 2);
            StrDoubleLines(dst, stride);
            for (i = 0; i < 4; i++) {
                rows = StrReadBlock(&reader, gStrQuant[MATRIX_Y], block);
                StrTransformBlock(block, rows, dst + 1 + (i & 1) * 16 + (i >> 1) * 8 * stride, 2, stride);
            }
        }
    }
}
