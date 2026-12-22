#include "common.h"
#include "psyq/libgpu.h"
#include "game/collision.h"
#include "game/main.h"
#include "game/map.h"
#include "game/player.h"

u8 kProbeTopRowMask[8];
u8 kProbeBottomRowMask[8];
short gMapPixelWidth;
short gMapPixelHeight;
u8 *gMapShapes;
u8 *gMapAttrs;

short gMapWidth;

u8 kFootMaskLeft[8];
u8 kFootMaskRight[8];

#define TILE(x, y) gMapShapes[((y) >> 3) * gMapWidth + ((x) >> 3)]

#define BUMP \
    if (dir >= 0) { \
        res = 2; \
    } else { \
        res = 3; \
    } \
    goto sw;

#define SCAN_FLOOR() \
    do { \
        lift = 0; \
        sny = ny; \
        bx = (nx >> 8) - 8; \
        top = (ny >> 8) - 0x10; \
        y0 = py0; \
        if (top < -0x20) { \
            y0 = top = -0x20; \
        } \
        if (top >= gMapPixelHeight) { \
            y0 = top = gMapPixelHeight; \
        } \
        p = gMapShapes + (top >> 3) * gMapWidth + (bx >> 3); \
        q = buf; \
        a = bx & 7; \
        b = top & 0xFFF8; \
        c2 = &kTileSolidBottom[p[gMapWidth * 2]][a]; \
        c1 = &kTileSolidBottom[p[gMapWidth]][a]; \
        c0 = &kTileSolidBottom[p[0]][a]; \
        s = p + 1; \
        for (i = 16; i != 0; i--) { \
            *q = *c0 + b; \
            if (*c1) { \
                *q = *c1 + b + 8; \
                if (*c2) { \
                    *q = *c2 + b + 0x10; \
                } \
            } \
            q++; \
            c0++; \
            c1++; \
            c2++; \
            if ((++a & 7) == 0) { \
                c0 = kTileSolidBottom[s[0]]; \
                c2 = kTileSolidBottom[s[gMapWidth * 2]]; \
                c1 = kTileSolidBottom[s[gMapWidth]]; \
                s++; \
            } \
        } \
        a = top; \
        q = buf; \
        for (i = 16; i != 0; i--) { \
            if (a < *q) { \
                a = *q; \
            } \
            q++; \
        } \
    } while (0)

#define ABS_DIFF(d, x, y) \
    do { \
        (d) = (x) - (y); \
        if ((d) < 0) { \
            (d) = -(d); \
        } \
    } while (0)

#define LAND_ON_FLOOR() \
    do { \
        flags |= 0x4000; \
        ny = (a << 8) + 0x1000; \
        m50 = kCeilingLeftSlopeFlag[TILE(bx, buf[0])] | kCeilingRightSlopeFlag[TILE(bx + 15, buf[15])]; \
    } while (0)

#define SCAN_CEILING() \
    do { \
        bx = (nx >> 8) - 8; \
        top = (ny >> 8) + 0xF; \
        y0 = py0; \
        if (top < 0) { \
            y0 = top = 0; \
        } \
        if (top >= gMapPixelHeight + 0x1F) { \
            y0 = top = gMapPixelHeight + 0x1F; \
        } \
        p = gMapShapes + (top >> 3) * gMapWidth + (bx >> 3); \
        q = buf; \
        a = bx & 7; \
        b = top & 0xFFF8; \
        c3 = &kTileSolidTop[*(p - gMapWidth * 3)][a]; \
        c2 = &kTileSolidTop[*(p - gMapWidth * 2)][a]; \
        c1 = &kTileSolidTop[*(p - gMapWidth)][a]; \
        c0 = &kTileSolidTop[p[0]][a]; \
        s = p + 1; \
        for (i = 16; i != 0; i--) { \
            *q = *c0 + b; \
            if (*c1 < 8) { \
                *q = *c1 + b - 8; \
                if (*c2 < 8) { \
                    *q = *c2 + b - 0x10; \
                    if (*c3 < 8) { \
                        *q = *c3 + b - 0x18; \
                    } \
                } \
            } \
            q++; \
            c0++; \
            c1++; \
            c2++; \
            c3++; \
            if ((++a & 7) == 0) { \
                c0 = kTileSolidTop[s[0]]; \
                c3 = kTileSolidTop[*(s - gMapWidth * 3)]; \
                c2 = kTileSolidTop[*(s - gMapWidth * 2)]; \
                c1 = kTileSolidTop[*(s - gMapWidth)]; \
                s++; \
            } \
        } \
        m48 = kLeftFootSlopeBits[TILE(bx, buf[0])] | kRightFootSlopeBits[TILE(bx + 15, buf[15])]; \
        mask = m48 | kLeftFootSlopeBits[TILE(bx + 7, buf[7])] | kRightFootSlopeBits[TILE(bx + 8, buf[8])]; \
        a = top + 1; \
        q = buf; \
        b = top; \
        c0 = kFootSlopeOffset[mask]; \
        for (i = 16; i != 0; i--) { \
            if (*q + *c0 < a) { \
                a = *q + *c0; \
            } \
            if (*q < b) { \
                b = *q; \
            } \
            q++; \
            c0++; \
        } \
        lift = b - a; \
    } while (0)

#define SCAN_HEADROOM() \
    do { \
        y0 = a - 0x20; \
        p = gMapShapes + (y0 >> 3) * gMapWidth + (bx >> 3); \
        col = bx & 7; \
        k = y0 & 0xFFF8; \
        b = y0; \
        c2 = &kTileSolidBottom[p[gMapWidth * 2]][col]; \
        c1 = &kTileSolidBottom[p[gMapWidth]][col]; \
        c0 = &kTileSolidBottom[p[0]][col]; \
        s = p + 1; \
        for (n = 16; n != 0; n--) { \
            v = *c0 + k; \
            if (*c1) { \
                v = *c1 + k + 8; \
                if (*c2) { \
                    v = *c2 + k + 0x10; \
                } \
            } \
            c0++; \
            c1++; \
            c2++; \
            if ((++col & 7) == 0) { \
                c2 = kTileSolidBottom[s[gMapWidth * 2]]; \
                c1 = kTileSolidBottom[s[gMapWidth]]; \
                c0 = kTileSolidBottom[s[0]]; \
                s++; \
            } \
            if (v > b) { \
                b = v; \
            } \
        } \
        if (b > y0) { \
            BUMP \
        } \
    } while (0)

#define SET_WALL_PROBE() \
    do { \
        bx = (nx >> 8) - 8; \
        top = (ny >> 8) - 8; \
        if (top < -0x18) { \
            top = -0x18; \
        } \
        if (top >= gMapPixelHeight + 8) { \
            top = gMapPixelHeight + 8; \
        } \
    } while (0)

int CollideMove16x32(Player *o) {
    short buf[24];
    int nx, ny, sny, ox;
    short px0, py0;
    short dir;
    short flags;
    short res, count;
    short bx, top, y0;
    short a, b, v, k;
    short i, n;
    short d, r;
    short x2, sx, sy;
    short col;
    short *c0, *c1, *c2, *c3;
    short *q;
    u8 *p, *s;
    short m48, m50, mask;
    short lift;
    u8 hit;
    int hi;

    ox = o->x;
    m48 = flags = 0;
    px0 = (ox >> 8) - 8;
    py0 = (o->y >> 8) + 0x10;
    nx = ox + o->vx;
    ny = o->y + o->vy;
    dir = o->vx;
    if ((nx >> 8) - 8 < 0) {
        nx = 0x800;
        flags = 0x2000;
    }
    if ((nx >> 8) + 8 > (short)((unsigned short)gMapPixelWidth)) {
        nx = ((short)((unsigned short)gMapPixelWidth) - 8) << 8;
        flags = (flags & ~0x2000) | 0x1000;
    }
    count = 3;
    do {
        m50 = res = 0;
        SCAN_FLOOR();
        if (a > top) {
            ABS_DIFF(b, bx, px0);
            if ((a - (y0 - 0x20)) * 2 > b + 2) {
                r = buf[15] >= a;
                if ((d = buf[0] >= a) && r) {
                    BUMP
                }
                if (d && !r && dir < 0) {
                    for (i = 14; i >= 0; i--) {
                        if (buf[i] >= a) {
                            break;
                        }
                    }
                    if (i >= 0 && kCeilingSlopeAtLeft[TILE(bx + i, a - 1)]) {
                        nx = (bx + i + 9) << 8;
                        flags = (flags & ~0x1000) | 0x2000;
                        res = 1;
                        goto sw;
                    }
                    res = 3;
                    goto sw;
                } else if (!d && r && dir > 0) {
                    for (i = 1; i < 16; i++) {
                        if (buf[i] >= a) {
                            break;
                        }
                    }
                    if (i < 16 && kCeilingSlopeAtRight[TILE(bx + i, a - 1)]) {
                        nx = ((bx + i) << 8) - 0x701;
                        flags = (flags & ~0x2000) | 0x1000;
                        res = 1;
                        goto sw;
                    }
                    res = 2;
                    goto sw;
                }
            }
            LAND_ON_FLOOR();
        }

        SCAN_CEILING();
        if (a <= top) {
            k = 8;
            b = bx - px0;
            if (b < 0) {
                b = -b;
                k = 2;
            }
            d = lift - o->footSink;
            if (d < 0) {
                d = 0;
            }
            if (d >= 4) {
                d = 3;
            }
            if (flags & 0x4000) {
                flags &= 0x3FFF;
                BUMP
            }
            if (mask & k) {
                if (y0 - a > b * 2 + 3 + d) {
                    BUMP
                }
            } else {
                if ((y0 - a) * 2 > b + 6 + d * 2) {
                    BUMP
                }
            }
            SCAN_HEADROOM();
            flags |= 0x8000;
            ny = (a << 8) - 0xF01;
        }

        SET_WALL_PROBE();
        p = gMapShapes + (top >> 3) * gMapWidth;
        if (kTileColumnMasks[p[bx >> 3]][bx & 7] || kTileColumnMasks[p[(bx >> 3) + gMapWidth]][bx & 7]) {
            res = 3;
        } else {
            x2 = (nx >> 8) + 7;
            if (kTileColumnMasks[p[x2 >> 3]][x2 & 7] || kTileColumnMasks[p[(x2 >> 3) + gMapWidth]][x2 & 7]) {
                res = 2;
            }
        }
    sw:
        if (res == 0) {
            break;
        }
        switch (res) {
        case 2:
            nx = (((bx + 0xF) & 0xFFF8) << 8) - 0x701;
            ny = sny;
            if (nx < 0 || nx < ox - 0x200) {
                flags |= 1;
                count = 0;
            }
            flags = (flags & ~0x2000) | 0x1000;
            break;
        case 3:
            nx = ((bx & 0xFFF8) + 0x10) << 8;
            ny = sny;
            if (nx >= (short)((unsigned short)gMapPixelWidth) << 8 || nx > ox + 0x200) {
                flags |= 1;
                count = 0;
            }
            flags = (flags & ~0x1000) | 0x2000;
            break;
        }
    } while (--count >= 0);
    hi = 0;
    if (!(flags & 1)) {
        o->x = nx;
        o->y = ny;
        o->footSink = lift;
        if (flags & 0x8000) {
            top = (ny >> 8) + 0x10;
            sy = top & 7;
            bx = (nx >> 8) - 8;
            sx = bx & 7;
            k = (top >> 3) * gMapWidth + (bx >> 3);
            flags = (flags & ~0xF00) | ((m48 & 0xF) << 8);
            hit = 0;
            if (kTileRowMasks[gMapShapes[k]][sy] & kFootMaskLeft[sx]) {
                hit = gMapAttrs[k];
            }
            if (kTileRowMasks[gMapShapes[k + 1]][sy] && hit < gMapAttrs[k + 1]) {
                hit = gMapAttrs[k + 1];
            }
            if ((kTileRowMasks[gMapShapes[k + 2]][sy] & kFootMaskRight[sx]) && hit < gMapAttrs[k + 2]) {
                hit = gMapAttrs[k + 2];
            }
            sy -= 6;
            if (sy < 0) {
                sy &= 7;
                k -= gMapWidth;
            }
            if ((kTileRowMasks[gMapShapes[k]][sy] & kFootMaskLeft[sx]) && hit < gMapAttrs[k]) {
                hit = gMapAttrs[k];
            }
            if (kTileRowMasks[gMapShapes[k + 1]][sy] && hit < gMapAttrs[k + 1]) {
                hit = gMapAttrs[k + 1];
            }
            if ((kTileRowMasks[gMapShapes[k + 2]][sy] & kFootMaskRight[sx]) && hit < gMapAttrs[k + 2]) {
                hit = gMapAttrs[k + 2];
            }
            hi = hit;
        } else {
            flags &= ~0xF00;
        }
        if (flags & 0x4000) {
            flags = (flags & ~0xC0) | m50;
        } else {
            flags &= ~0xC0;
        }
    }
    return (hi << 16) | (u16)flags;
}

short MapIsRowBlocked16(short x, short y) {
    short i;
    short end;
    short sub;
    short mask;
    u8 *p;

    x -= 8;
    if (y < 0) {
        y = 0;
    }
    if (y > gMapPixelHeight) {
        y = gMapPixelHeight;
    }
    if ((u16)x > (u16)(((unsigned short)gMapPixelWidth) - 0x10)) {
        return -1;
    }
    i = x & 7;
    sub = y & 7;
    mask = 0xFF << i;
    p = gMapShapes + (x >> 3) + (y >> 3) * gMapWidth;
    end = i | 0x10;
    for (; i < end; i = (i + 8) & ~7, p++) {
        if (end - i < 8) {
            mask &= (0xFF << (end - i)) ^ 0xFF;
        }
        if (kTileRowMasks[*p][sub] & mask) {
            return -1;
        }
        mask = 0xFF;
    }
    return 0;
}

/* q = p + 1 is computed before the first test, so reorg fills that bnez slot with it (not nm = ~m).
   The int t (product) gets tied to (py >> 3) by local-alloc, giving the target's a1. */
u8 kBoxTopRowMask[8];
#define TCOL(p, a, b) (kTileColumnMasks[*(p)][a] | kTileColumnMasks[*(p)][b])

short MapIsBoxBlocked16x32(short x, short y) {
    short s;
    short c;
    short px, py;
    int t;
    u8 m;
    int nm;
    u8 *p;
    u8 *q;

    py = y - 0x10;
    px = x - 8;
    if (py < -0x20) {
        py = -0x20;
    }
    if (py > gMapPixelHeight) {
        py = gMapPixelHeight;
    }
    if ((u16)px > (u16)(((unsigned short)gMapPixelWidth) - 0x10)) {
        return -1;
    }
    t = py >> 3;
    t *= gMapWidth;
    p = gMapShapes + (px >> 3) + t;
    m = kBoxTopRowMask[py & 7];
    nm = ~m;
    c = s = px & 7;
    do {
    q = p + 1;
    if (TCOL(p, c, 7) & m) {
        goto fail;
    }
    p += gMapWidth;
    if (TCOL(p, c, 7)) {
        goto fail;
    }
    p += gMapWidth;
    if (TCOL(p, c, 7)) {
        goto fail;
    }
    p += gMapWidth;
    if (TCOL(p, c, 7)) {
        goto fail;
    }
    p += gMapWidth;
    if (nm & TCOL(p, c, 7)) {
        goto fail;
    }
    if (c != 0) {
        p = q;
        if (TCOL(p, 0, 7) & m) {
            goto fail;
        }
        q = p + 1;
        p += gMapWidth;
        if (TCOL(p, 0, 7)) {
            goto fail;
        }
        p += gMapWidth;
        if (TCOL(p, 0, 7)) {
            goto fail;
        }
        p += gMapWidth;
        if (TCOL(p, 0, 7)) {
            goto fail;
        }
        p += gMapWidth;
        if (nm & TCOL(p, 0, 7)) {
            goto fail;
        }
    }
    p = q;
    c = (s + 0xF) & 7;
    if (TCOL(p, c, 0) & m) {
        goto fail;
    }
    p += gMapWidth;
    if (TCOL(p, c, 0)) {
        goto fail;
    }
    p += gMapWidth;
    if (TCOL(p, c, 0)) {
        goto fail;
    }
    p += gMapWidth;
    if (TCOL(p, c, 0)) {
        goto fail;
    }
    p += gMapWidth;
    if (nm & TCOL(p, c, 0)) {
        goto fail;
    }
    } while (0);
    return 0;
fail:
    return -1;
}

short MapCollectRowMasks(short idx, short bx, short h, u8 m0, u8 m1, short n, u8 *out) {
    u8 *ptr[8];
    u8 buf[8];
    u8 *p0;
    u8 *p1;
    u8 a, b, c;
    short i, j, k, t, idx2;

    if (n >= 8) {
        FatalError();
    }
    b = 0;
    a = 0;
    k = bx;
    t = idx;
    p0 = &kTileColumnMasks[gMapShapes[idx]][bx];
    idx2 = idx + gMapWidth * n;
    p1 = &kTileColumnMasks[gMapShapes[idx2]][bx];
    for (i = 1; i < n; i++) {
        buf[i] = 0;
        ptr[i] = &kTileColumnMasks[gMapShapes[idx + gMapWidth * i]][bx];
    }
    for (j = 0; j < h; j++) {
        a |= *p0++;
        b |= *p1++;
        for (i = 1; i < n; i++) {
            buf[i] |= *ptr[i]++;
        }
        if (++k >= 8) {
            k = 0;
            t++;
            idx2++;
            p0 = kTileColumnMasks[gMapShapes[t]];
            p1 = kTileColumnMasks[gMapShapes[idx2]];
            for (i = 1; i < n; i++) {
                ptr[i] = kTileColumnMasks[gMapShapes[t + gMapWidth * i]];
            }
        }
    }
    a &= m0;
    out[0] = a;
    c = 0;
    for (i = 1; i < n; i++) {
        c |= out[i] = buf[i];
    }
    out[n] = b & m1;
    return (u8)(out[n] | (a | c));
}

short MapProbeBox12(int x, int y, u8 *out, short *pos) {
    short px, py;
    short bx, by;
    short h;
    short n, i;
    short idx;

    py = (y >> 8) - 6;
    by = py & 7;
    px = (x >> 8) - 6;
    bx = px & 7;
    if (py < -0xC) {
        py = -0xC;
        by = 4;
    }
    if (py >= gMapPixelHeight) {
        py = gMapPixelHeight;
        by = 0;
    }
    h = by + 0xC;
    if ((u16)px > (u16)(((unsigned short)gMapPixelWidth) - 0xC)) {
        out[0] = kProbeTopRowMask[by];
        n = ((h | 7) - by) >> 3;
        for (i = 1; i < n; i++) {
            out[i] = 0xFF;
        }
        out[n] = kProbeBottomRowMask[h & 7];
        return -1;
    }
    idx = gMapWidth * (py >> 3) + (px >> 3);
    pos[0] = px;
    pos[1] = py;
    pos[2] = bx;
    pos[3] = by;
    return MapCollectRowMasks(idx, bx, 0xC, kProbeTopRowMask[by], kProbeBottomRowMask[h & 7], h >> 3, out);
}

/* CollideMove12x12: the short `sx` (not an int) for the probed column makes the +5 arm two insns
   before combine, so jump.c keeps the if/else and cse2 cannot skip it: that gives the
   gMapPixelWidth reload. One `hit = 0` per direction (not one per exit) lowers hit's refs below
   the priority of (ny2 >> 8), which fixes the s7/fp order. */
u8 kBitMask[8];
u8 kFeetFirstColMask[8];
u8 kFeetLastColMask[8];

int CollideMove12x12(Player *o) {
    u8 out[8];
    short pos[4];
    short ty;
    short loop;
    short again;
    int ox, oy;
    int nx, ny, ny2;
    int av;
    short hit, flags, tx;
    short sx;
    short i, j, yy, x3, by;
    int m;
    int prev;
    u8 c;

    loop = 2;
    ox = o->x;
    hit = 0;
    oy = o->y;
    flags = hit;
    nx = ox + o->vx;
    ny = oy + o->vy;
    do {
        again = 1;
        ty = tx = -1;
        if (!MapProbeBox12(nx, ny, out, pos)) {
            o->x = nx;
            o->y = ny;
            return (hit << 16) | (u16)flags;
        }
        if ((u16)((nx >> 8) - 6) > (short)((unsigned short)gMapPixelWidth) - 0xC) {
            goto check;
        }
        by = pos[3];
        if (flags & 0xC000) {
            flags |= 1;
            return flags;
        }
        prev = 0;
        tx = -1;
        for (i = prev; i < 12; i++) {
            j = by + i;
            m = out[j >> 3] & kBitMask[j & 7];
            if (m) {
                if (tx < 0 && i != 0 && prev == 0) {
                    tx = i - 1;
                }
            } else if (prev && tx < 6) {
                ty = i;
                tx = -1;
            }
            prev = m;
        }
        if (ty < 0) {
            if (tx < 0) {
                goto check;
            }
        } else if (tx >= 0) {
            goto check;
        }
        av = o->vx;
        if (av < 0) {
            av = -av;
        }
        if (ty >= 0) {
            ny2 = (ny & 0xFFFF00) + (ty << 8);
            if (((ny2 >> 8) - (oy >> 8) - 1) * 2 > (av >> 8)) {
                goto check;
            }
            sx = nx >> 8;
            yy = ty + (ny >> 8) - 7;
            if ((MapTestPoint(sx - 6, yy) & 0x7E00) == 0x1E00) {
                goto check;
            }
            if ((MapTestPoint(sx + 5, yy) & 0x7E00) == 0x1C00) {
                goto check;
            }
            ny = ny2;
            flags = (flags & 0x3AFF) | 0x4100;
            hit = 0;
        }
        if (tx >= 0) {
            ny2 = (ny | 0xFF) + ((tx - 11) << 8);
            if (((oy >> 8) - (ny2 >> 8) - 1) * 2 > (av >> 8)) {
                goto check;
            }
            sx = nx >> 8;
            x3 = sx - 6;
            yy = tx + (ny >> 8) - 5;
            if ((MapTestPoint(x3, yy) & 0x7E00) == 0x1A00) {
                goto check;
            }
            if ((MapTestPoint(sx + 5, yy) & 0x7E00) == 0x1800) {
                goto check;
            }
            ny = ny2;
            flags = (flags & 0x3AFF) | 0x8400;
            {
                short px, py, bx, by, idx, s;
                int k;

                px = x3;
                py = (ny2 >> 8) + 0x1B;
                s = bx = px & 7;
                by = py & 7;
                if (py < -0xC) {
                    py = -0xC;
                    by = 4;
                }
                if (py >= gMapPixelHeight) {
                    py = gMapPixelHeight;
                    by = 0;
                }
                idx = gMapWidth * (py >> 3) + (px >> 3);
                m = kFeetFirstColMask[bx];
                for (i = hit = 0; i < 12; i += 8 - s, idx++, m = 0xFF, s = 0) {
                    k = 12 - i;
                    if (k < 8) {
                        m &= kFeetLastColMask[k];
                    }
                    if (m & kTileRowMasks[gMapShapes[idx]][by]) {
                        if (hit < gMapAttrs[idx]) {
                            hit = gMapAttrs[idx];
                        }
                    }
                }
            }
        }
        again = 0;
    check:
        if (again) {
            int x0;

            x0 = nx >> 8;
            if (x0 - 6 < 0) {
                nx = 0x600;
                flags = (flags & 0xFF) | 0x2000;
                continue;
            }
            if ((short)((unsigned short)gMapPixelWidth) < x0 + 6) {
                nx = ((short)((unsigned short)gMapPixelWidth) - 6) << 8;
                flags = (flags & 0xFF) | 0x1000;
                continue;
            }
            yy = 0;
            c = 0;
            if (ty >= 0 && tx < 0) {
                if (o->vx < 0) {
                    sx = (nx >> 8) - 6;
                } else {
                    sx = (nx >> 8) + 5;
                }
                yy = ty + (ny >> 8) - 7;
                if ((u16)sx < ((unsigned short)gMapPixelWidth) && (u16)yy < (u16)gMapPixelHeight) {
                    c = (MapTestPoint(sx, yy) >> 8) & 0x7F;
                }
            }
            if (ty < 0 && tx >= 0) {
                if (o->vx < 0) {
                    sx = (nx >> 8) - 6;
                } else {
                    sx = (nx >> 8) + 5;
                }
                yy = tx + (ny >> 8) - 5;
                if ((u16)sx < ((unsigned short)gMapPixelWidth) && (u16)yy < (u16)gMapPixelHeight) {
                    c = (MapTestPoint(sx, yy) >> 8) & 0x7F;
                }
            }
            if (o->vx < 0) {
                if ((c & 0xFA) == 0x1A) {
                    c = kTileRowMasks[c][yy & 7];
                    for (i = 0; i < 8; i++) {
                        if (!(c & kBitMask[i])) {
                            break;
                        }
                    }
                    j = i;
                    if (tx >= 0) {
                        j = i + (11 - tx) / 2;
                    }
                    if (ty >= 0) {
                        j = i + ty / 2;
                    }
                    if ((i ^ j) & 0xFFF8) {
                        i = (i & ~7) + 8;
                    } else {
                        i = j;
                    }
                    nx = ((nx - 0x600) & 0xFFF800) + ((i + 6) << 8);
                    if ((ox & 0xFFFF00) + 0x300 < nx) {
                        break;
                    }
                    flags = (flags & 0xFF) | 0x2800;
                } else {
                    nx = ((nx - 0x600) & 0xFFF800) + 0xE00;
                    if ((ox & 0xFFFF00) + 0x100 < nx) {
                        break;
                    }
                    flags = (flags & 0xFF) | 0x2000;
                }
                hit = 0;
            } else {
                if ((c & 0xFA) == 0x18) {
                    c = kTileRowMasks[c][yy & 7];
                    for (i = 7; i >= 0; i--) {
                        if (!(c & kBitMask[i])) {
                            break;
                        }
                    }
                    j = i;
                    if (tx >= 0) {
                        j = i - (11 - tx) / 2;
                    }
                    if (ty >= 0) {
                        j = i - ty / 2;
                    }
                    if (((i + 1) ^ (j + 1)) & 0xFFF8) {
                        i = ((i + 1) & ~7) - 1;
                    } else {
                        i = j;
                    }
                    nx = ((nx + 0x500) & 0xFFF800) + ((i - 5) << 8) + 0xFF;
                    if (nx < (ox & 0xFFFF00) - 0x300) {
                        break;
                    }
                    flags = (flags & 0xFF) | 0x1200;
                } else {
                    nx = ((nx + 0x500) & 0xFFF800) - 0x501;
                    if (nx < (ox & 0xFFFF00) - 0x100) {
                        break;
                    }
                    flags = (flags & 0xFF) | 0x1000;
                }
                hit = 0;
            }
        }
    } while (--loop != -1);
    flags |= 1;
    return flags;
}
