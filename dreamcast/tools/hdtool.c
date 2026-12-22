/* Helper of enhance.py, a program for the computer that builds the disc: makes pictures larger and packs data.

     hdtool waifu2x MODEL   makes a picture two times larger with the network of waifu2x
     hdtool edges           the same with a scaler that only moves existing texels along edges
     hdtool lz4             packs into an LZ4 block

   Input from stdin, output to stdout. A picture comes as 32-bit little endian values: width, height, number of
   colors of the palette (0: the texels are colors); then with 16 bits each: the colors, 1 or 0 for each color that may
   be used, the texels. The result has only the texels, 2 * width x 2 * height. The border of the picture goes on
   outside.

   Colors are those of the PlayStation: 5 bits each for red (lowest), green and blue, bit 15 marks colors for blending,
   0 is transparent.

   The arithmetic uses neither the mathematical library nor fused operations: the results are the same bits on every
   computer. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#if defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
#define FAST_CLONES __attribute__((target_clones("avx512f", "avx2", "default")))
#else
#define FAST_CLONES
#endif

#define BLEND_BIT 0x8000
#define LAYER_MAX 16
#define SIDE_MAX 16384 /* texels in each direction */

static void Fail(const char *message) {
    fprintf(stderr, "hdtool: %s\n", message);
    exit(1);
}

static void *Alloc(size_t size) {
    void *p = calloc(1, size ? size : 1);

    if (!p) {
        Fail("out of memory");
    }
    return p;
}

static uint8_t *ReadAll(FILE *file, size_t *size) {
    size_t used = 0, room = 1 << 16, got;
    uint8_t *data = Alloc(room);

    while ((got = fread(data + used, 1, room - used, file)) > 0) {
        used += got;
        if (used == room) {
            data = realloc(data, room *= 2);
            if (!data) {
                Fail("out of memory");
            }
        }
    }
    *size = used;
    return data;
}

static unsigned Get16(const uint8_t *p) {
    return p[0] | p[1] << 8;
}

static uint32_t Get32(const uint8_t *p) {
    return Get16(p) | (uint32_t)Get16(p + 2) << 16;
}

/* ---------------------------------------------------------------- pictures */

typedef struct {
    int w, h;
    int colorCount;
    uint16_t *colors;  /* palette */
    uint16_t *allowed; /* for each color */
    uint16_t *texels;
} Picture;

static void PictureRead(Picture *picture) {
    size_t size, count;
    uint8_t *data = ReadAll(stdin, &size);
    uint16_t *values;
    size_t i;

    if (size < 12) {
        Fail("no picture");
    }
    picture->w = Get32(data);
    picture->h = Get32(data + 4);
    picture->colorCount = Get32(data + 8);
    if (picture->w < 1 || picture->w > SIDE_MAX || picture->h < 1 || picture->h > SIDE_MAX || picture->colorCount < 0 ||
        picture->colorCount > 256) {
        Fail("bad size of the picture");
    }
    count = picture->colorCount * 2 + (size_t)picture->w * picture->h;
    if (size != 12 + count * 2) {
        Fail("the picture is not complete");
    }
    values = Alloc(count * 2);
    for (i = 0; i < count; i++) {
        values[i] = Get16(data + 12 + i * 2);
    }
    free(data);
    picture->colors = values;
    picture->allowed = values + picture->colorCount;
    picture->texels = values + picture->colorCount * 2;
    for (i = 0; picture->colorCount && i < (size_t)picture->w * picture->h; i++) {
        if (picture->texels[i] >= picture->colorCount) {
            Fail("a texel has no color");
        }
    }
}

static unsigned ColorOf(const Picture *picture, unsigned texel) {
    return picture->colorCount ? picture->colors[texel] : texel;
}

static void TexelsWrite(const uint16_t *texels, size_t count) {
    size_t i;

    for (i = 0; i < count; i++) {
        putchar(texels[i] & 0xFF);
        putchar(texels[i] >> 8);
    }
}

/* For a place outside the nearest one inside. */
static int Place(int i, int size) {
    return i < 0 ? 0 : i >= size ? size - 1 : i;
}

/* ---------------------------------------------------------------- waifu2x */

/* Network "vgg_7": layers of 3x3 convolutions without padding, between them leaky ReLU with 0.1. The input is the
   picture enlarged by repeating each texel, so each layer takes away a border of one texel. */
typedef struct {
    int inputs, outputs;
    float *weights; /* [output / LANES][3 * row + column][input][output % LANES] */
    float *biases;
} Layer;

#define LANES 16
#define LANES_OF(count) (((count) + LANES - 1) / LANES * LANES)

typedef float Lanes __attribute__((vector_size(LANES * sizeof(float)), aligned(4)));

static Layer gLayers[LAYER_MAX];
static int gLayerCount;

static float HalfToFloat(unsigned half) {
    int exponent = half >> 10 & 31;
    float value = (half & 0x3FF) / 1024.0f;

    if (exponent == 31) {
        Fail("bad number in the model");
    }
    if (exponent) {
        value += 1.0f;
    } else {
        exponent = 1;
    }
    for (; exponent > 15; exponent--) {
        value *= 2.0f;
    }
    for (; exponent < 15; exponent++) {
        value *= 0.5f;
    }
    return half & 0x8000 ? -value : value;
}

/* "W2XM", number of layers; each: inputs, outputs, then as half precision numbers the weights
   [output][input][row][column] and the biases. */
static void ModelLoad(const char *name) {
    FILE *file = fopen(name, "rb");
    uint8_t *data, *p, *end;
    size_t size;
    int i, in, out, k;

    if (!file) {
        Fail("cannot open the model");
    }
    data = ReadAll(file, &size);
    fclose(file);
    end = data + size;
    p = data + 8;
    if (size < 8 || memcmp(data, "W2XM", 4) || Get32(data + 4) > LAYER_MAX) {
        Fail("not a model");
    }
    gLayerCount = Get32(data + 4);
    for (i = 0; i < gLayerCount; i++) {
        Layer *layer = &gLayers[i];
        int stride;

        if (end - p < 8) {
            Fail("the model is not complete");
        }
        layer->inputs = Get32(p);
        layer->outputs = Get32(p + 4);
        p += 8;
        if (layer->inputs < 1 || layer->inputs > 1024 || layer->outputs < 1 || layer->outputs > 1024 ||
            end - p < (layer->inputs * 9 + 1) * layer->outputs * 2) {
            Fail("the model is not complete");
        }
        if (layer->inputs != (i ? gLayers[i - 1].outputs : 3)) {
            Fail("the layers of the model do not fit");
        }
        stride = LANES_OF(layer->outputs);
        layer->weights = Alloc(sizeof(float) * layer->inputs * 9 * stride);
        layer->biases = Alloc(sizeof(float) * stride);
        for (out = 0; out < layer->outputs; out++) {
            for (in = 0; in < layer->inputs; in++) {
                for (k = 0; k < 9; k++, p += 2) {
                    int block = out / LANES * 9 + k;

                    layer->weights[(block * layer->inputs + in) * LANES + out % LANES] = HalfToFloat(Get16(p));
                }
            }
        }
        for (out = 0; out < layer->outputs; out++, p += 2) {
            layer->biases[out] = HalfToFloat(Get16(p));
        }
    }
    if (!gLayerCount || gLayers[gLayerCount - 1].outputs != 3) {
        Fail("the model does not make a picture");
    }
    free(data);
}

#define ALIKE 4 /* texels that are computed at the same time: as many sums as there are registers */

/* One row of the output: `count` texels. rows: the three rows of the input; both have rounded up numbers of values for
   each texel. The part of the weights in the inner loops fits into the first cache. */
FAST_CLONES static void LayerRow(const Layer *layer, const float *const rows[3], float *dest, int count, int last) {
    int inputs = layer->inputs;
    int inStride = LANES_OF(inputs);
    int outStride = LANES_OF(layer->outputs);
    int x, out, k, in, i;

    for (out = 0; out < outStride; out += LANES) {
        for (x = 0; x < count; x++) {
            memcpy(dest + x * outStride + out, layer->biases + out, sizeof(Lanes));
        }
        for (k = 0; k < 9; k++) {
            const Lanes *weights = (const Lanes *)(layer->weights + (out / LANES * 9 + k) * inputs * LANES);
            const float *source = rows[k / 3] + k % 3 * inStride;

            for (x = 0; x + ALIKE <= count; x += ALIKE) {
                float *d = dest + x * outStride + out;
                const float *s = source + x * inStride;
                Lanes sum0 = *(Lanes *)d, sum1 = *(Lanes *)(d + outStride);
                Lanes sum2 = *(Lanes *)(d + 2 * outStride), sum3 = *(Lanes *)(d + 3 * outStride);

                for (in = 0; in < inputs; in++) {
                    Lanes weight = weights[in];

                    sum0 += weight * s[in];
                    sum1 += weight * s[inStride + in];
                    sum2 += weight * s[2 * inStride + in];
                    sum3 += weight * s[3 * inStride + in];
                }
                *(Lanes *)d = sum0;
                *(Lanes *)(d + outStride) = sum1;
                *(Lanes *)(d + 2 * outStride) = sum2;
                *(Lanes *)(d + 3 * outStride) = sum3;
            }
            for (; x < count; x++) {
                Lanes sum = *(Lanes *)(dest + x * outStride + out);

                for (in = 0; in < inputs; in++) {
                    sum += weights[in] * source[x * inStride + in];
                }
                *(Lanes *)(dest + x * outStride + out) = sum;
            }
        }
    }
    for (i = 0; !last && i < count * outStride; i++) {
        dest[i] = dest[i] < 0.0f ? dest[i] * 0.1f : dest[i];
    }
}

/* Runs the network for a part of the output: w x h texels at left, top. The layers take turns row by row, each keeps
   only its last three rows of input. */
static void EnlargePart(const Picture *picture, const float *rgb, float *dest, int left, int top, int w, int h) {
    float *rows[LAYER_MAX][3]; /* input of each layer */
    int filled[LAYER_MAX];
    int widths[LAYER_MAX];
    float *output = Alloc(sizeof(float) * LANES * w);
    int border = gLayerCount;
    int x, y, c, i, k;

    for (i = 0; i < gLayerCount; i++) {
        widths[i] = w + 2 * (border - i);
        filled[i] = 0;
        for (k = 0; k < 3; k++) {
            rows[i][k] = Alloc(sizeof(float) * LANES_OF(gLayers[i].inputs) * widths[i]);
        }
    }
    y = 0;
    for (k = 0; k < h + 2 * border; k++) {
        int sourceY = Place(top + k - border, picture->h * 2) / 2;
        float *row = rows[0][filled[0] % 3];

        for (x = 0; x < widths[0]; x++) {
            int sourceX = Place(left + x - border, picture->w * 2) / 2;

            for (c = 0; c < 3; c++) {
                row[x * LANES + c] = rgb[(sourceY * picture->w + sourceX) * 3 + c];
            }
        }
        filled[0]++;
        for (i = 0; i < gLayerCount && filled[i] >= 3; i++) {
            int last = i == gLayerCount - 1;
            const float *input[3];

            for (c = 0; c < 3; c++) {
                input[c] = rows[i][(filled[i] + c) % 3];
            }
            LayerRow(&gLayers[i], input, last ? output : rows[i + 1][filled[i + 1] % 3], widths[i] - 2, last);
            if (!last) {
                filled[i + 1]++;
                continue;
            }
            for (x = 0; x < w; x++) {
                for (c = 0; c < 3; c++) {
                    float value = output[x * LANES + c];

                    dest[((top + y) * picture->w * 2 + left + x) * 3 + c] =
                        value < 0.0f ? 0.0f : value > 1.0f ? 1.0f : value;
                }
            }
            y++;
        }
    }
    for (i = 0; i < gLayerCount; i++) {
        for (k = 0; k < 3; k++) {
            free(rows[i][k]);
        }
    }
    free(output);
}

#define PART_SIZE 96 /* so that the rows of all layers stay in the second cache */

/* Runs the network. rgb: w x h x 3 values from 0 to 1; returns 2w x 2h x 3. Parts without a texel of `needed`
   inside or beside them stay 0;
   with `flat` a part with only one color, also around it, keeps this color. */
static float *Enlarge(const Picture *picture, const float *rgb, const uint8_t *needed, int flat) {
    int w = picture->w * 2, h = picture->h * 2;
    int border = (gLayerCount + 1) / 2;
    float *result = Alloc(sizeof(float) * 3 * w * h);
    int left, top, x, y;

    for (top = 0; top < h; top += PART_SIZE) {
        for (left = 0; left < w; left += PART_SIZE) {
            int partW = w - left < PART_SIZE ? w - left : PART_SIZE;
            int partH = h - top < PART_SIZE ? h - top : PART_SIZE;
            const float *first = rgb + (top / 2 * picture->w + left / 2) * 3;
            int skip = 1;

            for (y = top / 2 - 1; skip && needed && y <= (top + partH) / 2; y++) {
                for (x = left / 2 - 1; x <= (left + partW) / 2; x++) {
                    skip &= !needed[Place(y, picture->h) * picture->w + Place(x, picture->w)];
                }
            }
            if (needed && skip) {
                continue;
            }
            skip = flat;
            for (y = top / 2 - border; skip && y < (top + partH) / 2 + border; y++) {
                for (x = left / 2 - border; x < (left + partW) / 2 + border; x++) {
                    int place = Place(y, picture->h) * picture->w + Place(x, picture->w);

                    skip &= !memcmp(rgb + place * 3, first, 3 * sizeof(float));
                }
            }
            if (!skip) {
                EnlargePart(picture, rgb, result, left, top, partW, partH);
                continue;
            }
            for (y = top; y < top + partH; y++) {
                for (x = left; x < left + partW; x++) {
                    memcpy(result + (y * w + x) * 3, first, 3 * sizeof(float));
                }
            }
        }
    }
    return result;
}

/* Gives the transparent texels the mean color of their neighbours, step by step outwards, so that the background does
   not come into the edges. */
static void Bleed(const Picture *picture, float *rgb, const uint8_t *opaque) {
    int w = picture->w, h = picture->h;
    uint8_t *done = Alloc(w * h), *next = Alloc(w * h);
    int x, y, dx, dy, c, changed = 1;

    memcpy(done, opaque, w * h);
    while (changed) {
        changed = 0;
        memcpy(next, done, w * h);
        for (y = 0; y < h; y++) {
            for (x = 0; x < w; x++) {
                float sum[3] = { 0, 0, 0 };
                float weight = 0;

                if (done[y * w + x]) {
                    continue;
                }
                for (dy = -1; dy <= 1; dy++) {
                    for (dx = -1; dx <= 1; dx++) {
                        int place = Place(y + dy, h) * w + Place(x + dx, w);
                        float part = dx && dy ? 1.0f : 2.0f;

                        if (done[place]) {
                            for (c = 0; c < 3; c++) {
                                sum[c] += rgb[place * 3 + c] * part;
                            }
                            weight += part;
                        }
                    }
                }
                if (weight > 0) {
                    for (c = 0; c < 3; c++) {
                        rgb[(y * w + x) * 3 + c] = sum[c] / weight;
                    }
                    next[y * w + x] = 1;
                    changed = 1;
                }
            }
        }
        memcpy(done, next, w * h);
    }
    free(done);
    free(next);
}

/* ---- choice of the colors ---- */

static float CubeRoot(float value) {
    float root = 0.5f + 0.5f * value;
    int i;

    if (value <= 0.0f) {
        return 0.0f;
    }
    for (i = 0; i < 24; i++) {
        root = (2.0f * root + value / (root * root)) / 3.0f;
    }
    return root;
}

/* 5-bit steps, on the screen about value^2.2; the square is near enough */
static float Linear(float value) {
    return value * value * (0.8f + 0.2f * value);
}

/* Oklab: distances in it are about those that the eye sees */
static void Perceived(const float *rgb, float *lab) {
    float r = Linear(rgb[0]), g = Linear(rgb[1]), b = Linear(rgb[2]);
    float l = CubeRoot(0.4122214708f * r + 0.5363325363f * g + 0.0514459929f * b);
    float m = CubeRoot(0.2119034982f * r + 0.6806995451f * g + 0.1073969566f * b);
    float s = CubeRoot(0.0883024619f * r + 0.2817188376f * g + 0.6299787005f * b);

    lab[0] = 0.2104542553f * l + 0.7936177850f * m - 0.0040720468f * s;
    lab[1] = 1.9779984951f * l - 2.4285922050f * m + 0.4505937099f * s;
    lab[2] = 0.0259040371f * l + 0.7827717662f * m - 0.8086757660f * s;
}

static void ColorToRgb(unsigned color, float *rgb) {
    rgb[0] = (color & 31) / 31.0f;
    rgb[1] = (color >> 5 & 31) / 31.0f;
    rgb[2] = (color >> 10 & 31) / 31.0f;
}

/* Finds the color number for each texel of the result. The blending bit is that of the texel in the original. */
static void ChooseColors(const Picture *picture, const float *rgb, const float *mask, uint16_t *dest) {
    int w = picture->w * 2, h = picture->h * 2;
    float (*lab)[3] = Alloc(sizeof(*lab) * (picture->colorCount + 1));
    int transparent = 0;
    int x, y, i, c;

    for (i = 0; i < picture->colorCount; i++) {
        float values[3];

        ColorToRgb(picture->colors[i], values);
        Perceived(values, lab[i]);
    }
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            const float *value = rgb + (y * w + x) * 3;
            unsigned source = picture->texels[(y / 2) * picture->w + x / 2];
            unsigned sourceColor = ColorOf(picture, source);
            unsigned best = source;

            if (mask && mask[(y * w + x) * 3 + 1] < 0.5f) {
                /* the transparent number of the nearest transparent texel: there can be several */
                int dx, dy, found = sourceColor == 0;

                for (dy = -1; dy <= 1 && !found; dy++) {
                    for (dx = -1; dx <= 1 && !found; dx++) {
                        unsigned other = picture->texels[Place(y / 2 + dy, picture->h) * picture->w +
                                                         Place(x / 2 + dx, picture->w)];

                        if (ColorOf(picture, other) == 0) {
                            best = other;
                            found = 1;
                        }
                    }
                }
                dest[y * w + x] = found ? best : (unsigned)transparent;
                transparent = dest[y * w + x];
                continue;
            }
            if (!picture->colorCount) {
                best = 0;
                for (c = 0; c < 3; c++) {
                    best |= (unsigned)(value[c] * 31.0f + 0.5f) << 5 * c;
                }
                best |= sourceColor & BLEND_BIT;
                if (best == 0) {
                    best = 1 << 10; /* the darkest color that is not transparent */
                }
            } else {
                float wanted[3];
                float bestDistance = 1e9f;
                int anyBit = sourceColor == 0;

                Perceived(value, wanted);
                for (i = 0; i < picture->colorCount; i++) {
                    unsigned color = picture->colors[i];
                    float distance = 0;

                    if (!picture->allowed[i] || color == 0 || (!anyBit && ((color ^ sourceColor) & BLEND_BIT))) {
                        continue;
                    }
                    for (c = 0; c < 3; c++) {
                        distance += (lab[i][c] - wanted[c]) * (lab[i][c] - wanted[c]);
                    }
                    if (distance < bestDistance) {
                        bestDistance = distance;
                        best = i;
                    }
                }
            }
            dest[y * w + x] = best;
        }
    }
    free(lab);
}

static void Waifu2x(const char *model) {
    Picture picture;
    float *rgb, *colors, *mask = NULL;
    uint8_t *opaque;
    uint16_t *dest;
    int count, i, holes = 0;

    ModelLoad(model);
    PictureRead(&picture);
    count = picture.w * picture.h;
    rgb = Alloc(sizeof(float) * 3 * count);
    opaque = Alloc(count);
    for (i = 0; i < count; i++) {
        unsigned color = ColorOf(&picture, picture.texels[i]);

        opaque[i] = color != 0;
        holes += color == 0;
        ColorToRgb(color, rgb + i * 3);
    }
    if (holes) {
        float *shape = Alloc(sizeof(float) * 3 * count);

        for (i = 0; i < count * 3; i++) {
            shape[i] = opaque[i / 3];
        }
        mask = Enlarge(&picture, shape, NULL, 1);
        free(shape);
        Bleed(&picture, rgb, opaque);
    }
    colors = Enlarge(&picture, rgb, opaque, 0);
    dest = Alloc(count * 4 * 2);
    ChooseColors(&picture, colors, mask, dest);
    TexelsWrite(dest, (size_t)count * 4);
}

/* ---------------------------------------------------------------- scaler for edges */

/* For pixel art with few colors and for letters: every texel becomes four, and the outer one of them takes the color
   of the other side where a slanted edge goes through it. The rule is that of the scaler xBR (Hyllian) in its form that
   keeps right angles, without mixing colors: the color numbers of the result are those of the neighbours, so it is
   right for every palette of the picture. */

#define DISTANCE_FULL 1000 /* transparent - visible; black - white is 1000 as well */
#define DISTANCE_SAME 60   /* below: counts as the same color */

static int Distance(unsigned a, unsigned b) {
    int red, green, blue, y, u, v;

    if (a == b) {
        return 0;
    }
    if (a == 0 || b == 0) {
        return DISTANCE_FULL;
    }
    red = (int)(a & 31) - (int)(b & 31);
    green = (int)(a >> 5 & 31) - (int)(b >> 5 & 31);
    blue = (int)(a >> 10 & 31) - (int)(b >> 10 & 31);
    y = 299 * red + 587 * green + 114 * blue; /* at most 31000 */
    u = -169 * red - 331 * green + 500 * blue;
    v = 500 * red - 419 * green - 81 * blue;
    return (abs(y) * 48 + abs(u) * 7 + abs(v) * 6) / (31 * 48);
}

static void Edges(void) {
    Picture picture;
    uint16_t *dest;
    int x, y, corner;

    PictureRead(&picture);
    dest = Alloc((size_t)picture.w * picture.h * 8);
    for (y = 0; y < picture.h; y++) {
        for (x = 0; x < picture.w; x++) {
            /* The names are those of the description of xBR, for the lower right corner:
                   a  b  c
                   d  e  f  f4
                   g  h  i  i4
                      h5 i5            The other corners are the same turned by 90 degrees. */
            for (corner = 0; corner < 4; corner++) {
                static const int kX[4] = { 1, 1, -1, -1 }; /* the corners: direction in x and y */
                static const int kY[4] = { 1, -1, 1, -1 };
                int sx = kX[corner], sy = kY[corner];
#define TEXEL(dx, dy) \
    picture.texels[Place(y + (dy) * sy, picture.h) * picture.w + Place(x + (dx) * sx, picture.w)]
#define COLOR(dx, dy) ColorOf(&picture, TEXEL(dx, dy))
#define SAME(a, b) (Distance(a, b) < DISTANCE_SAME)
                unsigned b = COLOR(0, -1), c = COLOR(1, -1), d = COLOR(-1, 0), e = COLOR(0, 0), f = COLOR(1, 0);
                unsigned g = COLOR(-1, 1), h = COLOR(0, 1), i = COLOR(1, 1);
                unsigned f4 = COLOR(2, 0), i4 = COLOR(2, 1), h5 = COLOR(0, 2), i5 = COLOR(1, 2);
                unsigned result = TEXEL(0, 0);
                int along, across;

                along = Distance(e, c) + Distance(e, g) + Distance(i, f4) + Distance(i, h5) + 4 * Distance(h, f);
                across = Distance(h, d) + Distance(h, i5) + Distance(f, i4) + Distance(f, b) + 4 * Distance(e, i);
                if (!SAME(e, f) && !SAME(e, h) && along < across &&
                    ((!SAME(f, b) && !SAME(f, c)) || (!SAME(h, d) && !SAME(h, g)) ||
                     (SAME(e, i) && ((!SAME(f, f4) && !SAME(f, i4)) || (!SAME(h, h5) && !SAME(h, i5)))) ||
                     SAME(e, g) || SAME(e, c))) {
                    result = Distance(e, f) <= Distance(e, h) ? TEXEL(1, 0) : TEXEL(0, 1);
                }
                dest[(y * 2 + (sy > 0)) * picture.w * 2 + x * 2 + (sx > 0)] = result;
            }
        }
    }
    TexelsWrite(dest, (size_t)picture.w * picture.h * 4);
}

/* ---------------------------------------------------------------- LZ4 */

#define LZ4_MIN_MATCH 4
#define LZ4_LAST_LITERALS 5 /* the block ends with at least so many bytes that are not copied */
#define LZ4_MATCH_LIMIT 12  /* the last match starts at least so far before the end */
#define LZ4_WINDOW 65535
#define HASH_BITS 16
#define SEARCH_STEPS 256

static uint8_t *PutLength(uint8_t *out, size_t length) {
    for (; length >= 255; length -= 255) {
        *out++ = 255;
    }
    *out++ = length;
    return out;
}

static uint8_t *PutSequence(uint8_t *out, const uint8_t *literals, size_t count, size_t match, size_t distance) {
    uint8_t *token = out++;

    *token = (count < 15 ? count : 15) << 4;
    if (count >= 15) {
        out = PutLength(out, count - 15);
    }
    memcpy(out, literals, count);
    out += count;
    if (match) {
        match -= LZ4_MIN_MATCH;
        *out++ = distance & 0xFF;
        *out++ = distance >> 8;
        *token |= match < 15 ? match : 15;
        if (match >= 15) {
            out = PutLength(out, match - 15);
        }
    }
    return out;
}

static unsigned Hash(const uint8_t *p) {
    return Get32(p) * 2654435761u >> (32 - HASH_BITS);
}

/* Longest match for pos among those with the same hash; places before pos are linked in `previous`. */
static size_t FindMatch(const uint8_t *data, size_t size, size_t pos, const int *heads, const int *previous,
                        size_t *distance) {
    size_t limit = size - LZ4_LAST_LITERALS, best = 0;
    int other = heads[Hash(data + pos)];
    int steps;

    for (steps = 0; other >= 0 && pos - other <= LZ4_WINDOW && steps < SEARCH_STEPS; steps++) {
        size_t length = 0;

        while (pos + length < limit && data[other + length] == data[pos + length]) {
            length++;
        }
        if (length > best) {
            best = length;
            *distance = pos - other;
        }
        other = previous[other];
    }
    return best >= LZ4_MIN_MATCH ? best : 0;
}

static void Lz4(void) {
    size_t size, pos = 0, start = 0, inserted = 0;
    uint8_t *data = ReadAll(stdin, &size);
    uint8_t *packed = Alloc(size + size / 255 + 16);
    uint8_t *out = packed;
    int *heads = Alloc(sizeof(int) << HASH_BITS);
    int *previous = Alloc(sizeof(int) * (size + 1));

    memset(heads, -1, sizeof(int) << HASH_BITS);
#define INSERT_UNTIL(end)                                  \
    for (; inserted < (end) && inserted + 4 <= size; inserted++) { \
        unsigned hash = Hash(data + inserted);             \
                                                           \
        previous[inserted] = heads[hash];                  \
        heads[hash] = inserted;                            \
    }
    while (pos + LZ4_MATCH_LIMIT <= size) {
        size_t distance = 0, nextDistance = 0, length, next;

        INSERT_UNTIL(pos)
        length = FindMatch(data, size, pos, heads, previous, &distance);
        if (!length) {
            pos++;
            continue;
        }
        /* a longer match one byte later is better */
        while (pos + 1 + LZ4_MATCH_LIMIT <= size) {
            INSERT_UNTIL(pos + 1)
            next = FindMatch(data, size, pos + 1, heads, previous, &nextDistance);
            if (next <= length) {
                break;
            }
            length = next;
            distance = nextDistance;
            pos++;
        }
        out = PutSequence(out, data + start, pos - start, length, distance);
        pos += length;
        start = pos;
    }
    out = PutSequence(out, data + start, size - start, 0, 0);
    fwrite(packed, 1, out - packed, stdout);
}

int main(int argc, char **argv) {
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    if (argc == 3 && !strcmp(argv[1], "waifu2x")) {
        Waifu2x(argv[2]);
    } else if (argc == 2 && !strcmp(argv[1], "edges")) {
        Edges();
    } else if (argc == 2 && !strcmp(argv[1], "lz4")) {
        Lz4();
    } else {
        Fail("waifu2x MODEL | edges | lz4");
    }
    if (fflush(stdout) || ferror(stdout)) {
        Fail("cannot write");
    }
    return 0;
}
