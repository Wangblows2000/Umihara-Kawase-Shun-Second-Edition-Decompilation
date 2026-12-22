#include "common.h"

typedef struct Obj Obj;

struct Obj {
    u16 unk0;
    u16 pad2;
    int unk4;
    int unk8;
    int unkC;
    int unk10;
    u16 unk14;
    u16 unk16;
    u16 unk18;
    s16 unk1A;
};

u8 kPixelRowBits[8];
u8 *gMapShapes;
u8 *gMapAttrs;
u16 gMapPixelWidth;
short gMapPixelHeight;
u16 gMapWidth;
short gDrawBufferIndex;
short gRopeStepBudget;
short gMapBackHeight;
short gMapFrontHeight;
short gMapBackWidth;
short gMapFrontWidth;
short gCameraX;
short gCameraY;
short gCameraRatioX;
short gCameraRatioY;

typedef struct {
    s16 pad0[2];
    s16 x0;
    s16 y0;
    s16 pad8[6];
    s16 x1;
    s16 y1;
} Seg;

typedef struct {
    u8 addr[3];
    u8 len;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 w, h;
} Prim20; /* SPRT */

void *FileLoad(char *name, void *dest);
void FileRelease(void *);
int LoadImage(RECT *, void *); /* LoadImage */
void DrawSync(int);            /* DrawSync */
extern char *kBackgroundFiles[];

typedef struct {
    u32 tag;
    u32 code[2];
} Prim12; /* DR_MODE */

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u16 uv;
    u16 clut;
} Sprt16; /* SPRT_16 */

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u16 uv;
    u16 clut;
    s16 w, h;
} Sprt; /* SPRT */

extern u8 kTileColumnMasks[][8]; /* column masks per tile */
extern u8 kTileRowMasks[][8];
extern u16 gTileAttrMoveY[];
typedef struct {
    u8 pad0[0x38];
    u16 unk38; /* camera target x */
    u16 unk3A; /* camera target y */
} PlayerCam;
extern PlayerCam gPlayer;
typedef struct {
    u8 tp;   /* draw-mode / tpage index, 0 = empty */
    u8 clut; /* index into gMapCluts */
    u16 uv;
} Byte4; /* BG map cell */
extern Byte4 gMapFrontCells[];
extern Byte4 gMapBackCells[];
extern u16 gMapCluts[];
extern s16 gMapPolys[];
void FatalError(void);
extern Prim12 gMapDrawModes[];
u16 GetClut(int, int); /* GetClut */
u16 GetTPage(int, int, int, int); /* GetTPage */
void SetDrawMode(void *, int, int, int, void *); /* SetDrawMode */
typedef struct {
    u8 data[0x2284];
} BgPrims;
typedef struct {
    u8 data[0x3310];
} FgPrims;
extern BgPrims gFrontTilePackets[];
extern FgPrims gBackTilePackets[];
void *MapBuildFrontTiles(short, short, Byte4 *, void *);
void SetSprt16(void *); /* SetSprt16 */
void SetShadeTex(void *, int); /* SetSemiTrans */
void SetSemiTrans(void *, int); /* SetShadeTex */
void *MapBuildBackTiles(short, short, Byte4 *, void *);
void SetSprt(void *); /* SetSprt */
void MapDrawPolys(void);
void AddPrims(void *, void *, void *); /* AddPrims */
extern u16 kLureOffsets[][2];
short MapTraceLine(short, short, short, short, short *);
extern Prim12 gBackgroundLeftModes[];
extern Prim12 gBackgroundRightModes[];
extern Prim20 gBackgroundLeftSprites[];
extern Prim20 gBackgroundRightSprites[];

/* Tile collision probe: tests the 4x4 box around (x, y) against the 1bpp
 * tile shapes. Returns (highest attribute hit << 16) | hit mask.
 * mhi must be short: sched1 then treats its set as non-birthing, so mask
 * overlaps px >> 3 and gets $a0. hit must be narrower than best, or
 * reload_cse turns the second zero into a copy.
 * The & 0xFF in the loop does not change the stored value. The evidence for
 * it is the target's `or hit, hit, b`: with a char or u8 hit, `hit |= b` and
 * the other plain forms tried swap the two operands; with a short hit the
 * order is right but best is zeroed by a copy; an int hit gets both wrong. It is the same mask as
 * in the return (plain char is signed); its wording in the loop is inferred. */
int MapTestBox4(short x, short y)
{
    short px, py;
    short i;
    short row;
    short end;
    int tx, ty;
    unsigned int mask, mlo;
    short mhi;
    short best;
    char hit;
    u8 *pa, *pb;
    short h0, h1;
    short b;

    py = y - 2;
    px = x - 2;
    if (py < -0x10) {
        py = -0x10;
    }
    if (py >= gMapPixelHeight + 0x10) {
        py = gMapPixelHeight + 0x10;
    }
    mask = 0xF;
    hit = 0;
    best = 0;
    mask <<= px & 7;
    mhi = mask >> 8;
    mlo = mask;
    ty = py >> 3;
    tx = px >> 3;
    row = gMapWidth * ty + tx;
    i = py & 7;
    end = i + 4;
    while (i < end) {
        pa = &kTileRowMasks[gMapShapes[row]][i & 7];
        pb = &kTileRowMasks[gMapShapes[row + 1]][i & 7];
        h0 = gMapAttrs[row];
        h1 = gMapAttrs[row + 1];
        do {
            b = (*pa++ & mlo) | (*pb++ & mhi);
            if (b) {
                if ((mlo & b) && best < h0) {
                    best = h0;
                }
                if ((mhi & b) && best < h1) {
                    best = h1;
                }
            }
            hit = b | (hit & 0xFF);
            i++;
        } while ((i & 7) && i < end);
        row += gMapWidth;
    }
    return (best << 16) | (hit & 0xFF);
}

/* Move o by its velocity (unkC, unk10), pushing it out of the terrain: try up
 * to 7 px up, then 7 px down, then back along x; 3 attempts. Returns
 * height << 16 | flags, or 1 if the move is blocked.
 * hit is never set after `hit = 0`, so `hit << 16` adds nothing at run time.
 * The evidence for it is the target frame: the 4 bytes at sp+0x2C, between
 * two used spill slots, are never touched, and without the term the hole
 * goes away and the frame is 8 bytes smaller. The wording is inferred from
 * the same return in CollideMove12x12, where hit is a real height.
 * The backward scan for unkC >= 0 counts in i but then tests j, so the
 * partial step back is never taken (kept from the original). */
int MapMoveBox4(Obj *o)
{
    short ox, oy;
    short n;
    int nx, ny;
    short tx, ty;
    short i, j;
    int r, t, last;
    int lim;
    short hit, fl;

    hit = 0;
    fl = 0;
    n = 0;
    ox = o->unk4 >> 8;
    oy = o->unk8 >> 8;
    nx = o->unk4 + o->unkC;
    ny = o->unk8 + o->unk10;
    do {
        if ((nx >> 8) < 2) {
            nx = 0x200;
            fl |= 0x2000;
        }
        if ((nx >> 8) > (short)gMapPixelWidth - 2) {
            nx = ((short)gMapPixelWidth - 2) << 8;
            fl |= 0x1000;
        }
        tx = nx >> 8;
        ty = ny >> 8;
        r = MapTestBox4(tx, ty);
        if (r == 0) {
            o->unk4 = nx;
            o->unk8 = ny;
            return (hit << 16) | (u16)fl;
        }
        t = r;
        last = t;
        for (i = 1; i < 8; i++) {
            if (ty - i >= oy - 4) {
                t = MapTestBox4(tx, ty - i);
                if (t == 0) {
                    break;
                }
            }
            last = t;
        }
        if (i < 8) {
            o->unk4 = nx;
            o->unk8 = ((ny - (i << 8)) | 0xFF) + 0x100;
            return (fl & 0x3FFF) | 0x8000 | (last & ~0xFFFF);
        }
        t = r;
        last = t;
        for (j = 1; j < 8; j++) {
            if (ty + j <= oy + 4) {
                t = MapTestBox4(tx, ty + j);
                if (t == 0) {
                    break;
                }
            }
            last = t;
        }
        if (j < 8) {
            o->unk4 = nx;
            o->unk8 = (ny + (j << 8)) & ~0xFF;
            return (fl & 0x3FFF) | 0x4000 | (last & ~0xFFFF);
        }
        if (o->unkC >= 0) {
            lim = ((nx + 0x200) & 0xFFF800) - 0x200;
            i = 1;
            do {
                if (tx - i >= ox - 3 && lim < (tx - i) << 8) {
                    t = MapTestBox4(tx - i, ty);
                    if (t == 0) {
                        break;
                    }
                }
                i++;
            } while (i < 8);
            if (j < 8) {
                nx -= i << 8;
            } else {
                nx = lim;
            }
            if (nx < (ox << 8) - 0x300) {
                return 1;
            }
            fl = (fl & 0xFFF) | 0x1000;
        } else {
            lim = ((nx - 0x200) & 0xFFF800) + 0xA00;
            j = 1;
            do {
                if (tx + j <= ox + 3 && (tx + j) << 8 < lim) {
                    t = MapTestBox4(tx + j, ty);
                    if (t == 0) {
                        break;
                    }
                }
                j++;
            } while (j < 8);
            if (j < 8) {
                nx += j << 8;
            } else {
                nx = lim;
            }
            if ((ox << 8) + 0x300 < nx) {
                return 1;
            }
            fl = (fl & 0xFFF) | 0x2000;
        }
        n++;
    } while (n < 3);
    return 1;
}

int ObjectMoveBox16x32(Obj *o)
{
    int v;

    v = CollideMove16x32(o);
    o->unk1A = (v >> 16) & 0xFF;
    o->unk0 = (o->unk0 & 0xF0FF) | (v & 0xF00);
    return v;
}

int ObjectMoveBox12(Obj *o)
{
    int v;

    v = CollideMove12x12(o);
    o->unk1A = (v >> 16) & 0xFF;
    o->unk0 &= 0xF0FF;
    return v;
}

int ObjectMoveBox4(Obj *o)
{
    int v;

    v = MapMoveBox4(o);
    o->unk1A = (v >> 16) & 0xFF;
    o->unk0 &= 0xF0FF;
    return v;
}

short MapTestBox12(short x, short y)
{
    int a[2];
    int b[2];

    return MapProbeBox12(x << 8, y << 8, a, b);
}

short MapTestPoint(short x, short y)
{
    short idx;
    u8 c;
    int bit;

    if ((u16)x >= gMapPixelWidth) {
        return -1;
    }
    if (y < 0) {
        y = -1;
    }
    if (gMapPixelHeight < y) {
        y = gMapPixelHeight;
    }
    idx = gMapWidth * (y >> 3) + (x >> 3);
    c = gMapShapes[idx];
    bit = kTileColumnMasks[c][x & 7] & kPixelRowBits[y & 7];
    if (bit) {
        return (c << 8) | (short)(gMapAttrs[idx] | 0x8000);
    }
    return 0;
}

typedef struct {
    short x, y;
    short unk4, unk6;
    short flags;
    u8 unkA;
    u8 unkB;
    short unkC, unkE;
} RSeg; /* rope segment, 0x10 */

typedef struct {
    u8 pad0[0x38];
    short unk38;
    short unk3A;
    u8 pad3C[0x30];
    short unk6C;
    u8 pad6E[0xE];
    short unk7C;
    u8 pad7E[0x1A];
    short unk98;
    u8 pad9A[0xA];
    short unkA4;
    RSeg seg[16];
} Rope;

int RopeUpdateAnchors(Rope *, short);
short RopeFindCorner(Rope *, RSeg *, short *, short *);
short MathLength2D(int, int);

/* Side of (x, y) relative to the segment's previous position (-1 or 0); the same test as
 * RopeSegmentSide. Inlined in RopeFindCorner and RopeUpdateAnchors: both targets contain this code, and the
 * separate copy of x that px stands for; that it was one inline function is inferred. */
static inline short RopeSegmentSideInline(RSeg *s, short x, short y)
{
    short px = x;
    short yy = y;
    short idx;
    int r;

    if ((u16)y >= (u16)gMapPixelHeight) {
        if (y < 0) {
            yy = 0;
        } else {
            yy = gMapPixelHeight - 1;
        }
    }
    idx = gMapWidth * (yy >> 3) + (px >> 3);
    if (gMapShapes[idx]) {
        y -= gTileAttrMoveY[gMapAttrs[idx]];
    }
    r = 0;
    if ((y - s->unk6) * (s[1].unk4 - s->unk4) - (x - s->unk4) * (s[1].unk6 - s->unk6) < 0) {
        r = -1;
    }
    return r;
}

/* Follows the tile outline from the hit point (buf[0], buf[1]) to the next corner. s[1] only gives the
 * side flag and the first direction. Fills out[] with the corner, the point beside it (offsets
 * kCornerOffsetX / kCornerOffsetY) and the new flags, and returns 0; returns -1 when the step budget
 * gRopeStepBudget runs out.
 * Every loop here is an ordinary one: loop.c itself moves the map width gMapWidth and the address
 * of kTileColumnMasks out of all of them (that gives $t7 and $a3). Each value it moves doubles the
 * insn count for the next loop level, so kTileBottomRows / kTileTopRows stay inside, as in the target.
 * With locals for the width and the table those two were moved as well.
 * C has several uses (x or y saved in the slope runs, row inside the tile, table index); the target
 * keeps all of them in $t1. */
extern short kRopeOutlineModes[];
extern u8 kTileTopRows[];
extern u8 kTileBottomRows[];
extern u16 kCornerOffsetX[];
extern u16 kCornerOffsetY[];
extern u16 kRopeDirectionOrder[];

short RopeFindCorner(Rope *o, RSeg *s, short *buf, short *out)
{
    short x, y;
    short fl;
    short dir;
    short mode;
    u8 *p, *sp, *q;
    u8 b, c;
    short dx, dy;
    short d1, d2;
    short nx, ny;
    short t;
    short A, B, C;
    short f;
    short ox;

    x = buf[0];
    y = buf[1];
    if (s[1].flags & 0x20) {
        fl = (s[1].flags & 0x10) << 9;
    } else {
        fl = RopeSegmentSideInline(s, x, y) & 0x2000;
    }
    dx = s[1].x - s->x;
    dy = s[1].y - s->y;
    A = dx;
    B = dy;
    dir = dx < 0 ? 8 : 0;
    dir |= dy < 0 ? 4 : 0;
    if (dx < 0) {
        A = -dx;
    }
    if (dy < 0) {
        B = -dy;
    }
    if (A >= B * 2) {
        dir |= 2;
    }
    if (A * 2 < B) {
        dir |= 3;
    }
    for (;;) {
        p = &gMapShapes[(x >> 3) + (y >> 3) * (short)gMapWidth];
        mode = kRopeOutlineModes[dir | (fl & 0x2000) >> 9];
        C = 0;
        switch (mode) {
        case 0:
            do {
                b = *p;
                ox = 7;
                if (!(c = b & 0x1F)) {
                    goto found;
                }
                if ((b & 0x16) == 0x16) {
                    if (b & 8) {
                        if ((dir & 3) == 3) {
                            for (;;) {
                                C = x;
                                sp = p;
                                c ^= 1;
                                f = c & 1;
                                if (!f) {
                                    p++;
                                    x += 8;
                                }
                                p -= (short)gMapWidth;
                                if (c != *p) {
                                    break;
                                }
                                y -= 8;
                            }
                            p = sp;
                            x = C;
                            ox = f ? 3 : 7;
                            C = 1;
                            if (ox != 7) {
                                goto found;
                            }
                            if (!(kTileColumnMasks[p[1]][0] & 2)) {
                                goto found;
                            }
                            p++;
                            x += 8;
                            continue;
                        } else {
                            for (;;) {
                                C = x;
                                sp = p;
                                c ^= 1;
                                f = c & 1;
                                if (f) {
                                    p--;
                                    x -= 8;
                                }
                                p += (short)gMapWidth;
                                if (c != *p) {
                                    break;
                                }
                                y += 8;
                            }
                            p = sp;
                            x = C;
                            ox = f ? 0 : 4;
                            C = 7;
                            if (!(kTileColumnMasks[p[(short)gMapWidth]][ox] & 1)) {
                                goto found;
                            }
                            p += (short)gMapWidth;
                            y += 8;
                            continue;
                        }
                    } else {
                        if ((dir & 3) == 2) {
                            for (;;) {
                                C = y;
                                sp = p;
                                c ^= 1;
                                if (c & 1) {
                                    p += (short)gMapWidth;
                                    y += 8;
                                }
                                p--;
                                if (c != *p) {
                                    break;
                                }
                                x -= 8;
                            }
                            p = sp;
                            y = C;
                            C = kTileBottomRows[c ^ 1] & 7;
                            ox = 1;
                            if (c != 7) {
                                goto found;
                            }
                            q = p + (short)gMapWidth;
                            if (!(kTileColumnMasks[*q][1] & 1)) {
                                goto found;
                            }
                            p = q;
                            y += 8;
                            continue;
                        } else {
                            for (;;) {
                                C = y;
                                sp = p;
                                c ^= 1;
                                f = c & 1;
                                if (!f) {
                                    p -= (short)gMapWidth;
                                    y -= 8;
                                }
                                p++;
                                if (c != *p) {
                                    break;
                                }
                                x += 8;
                            }
                            ox = 7;
                            p = sp;
                            y = C;
                            C = f ? 4 : 0;
                            if (!((kTileColumnMasks[p[1]][0] >> C) & 1)) {
                                goto found;
                            }
                            p++;
                            x += 8;
                            continue;
                        }
                    }
                } else {
                    C = kTileBottomRows[c];
                    if (!(C & 0x80)) {
                        if (!(c = p[1] & 0x1F)) {
                            goto found;
                        }
                        if (!((kTileColumnMasks[c][0] >> C) & 1)) {
                            goto found;
                        }
                        p++;
                        x += 8;
                        continue;
                    } else {
                        q = p + (short)gMapWidth;
                        C = 7;
                        if (!(*q & 0x1F) || !(kTileColumnMasks[*q & 0x1F][7] & 1)) {
                            if (!(c = p[1] & 0x1F)) {
                                goto found;
                            }
                            if (!(kTileColumnMasks[c][0] >> 7)) {
                                goto found;
                            }
                            p++;
                            x += 8;
                            continue;
                        }
                    }
                }
                p = q;
                y += 8;
                C = 0;
            } while ((gRopeStepBudget -= 3) > 0);
            return -1;
        case 1:
            do {
                b = *p;
                ox = 7;
                if (!(c = b & 0x1F)) {
                    goto found;
                }
                if ((b & 0x16) == 0x12) {
                    if (b & 8) {
                        if ((dir & 3) == 3) {
                            for (;;) {
                                C = x;
                                sp = p;
                                c ^= 1;
                                f = c & 1;
                                if (!f) {
                                    p++;
                                    x += 8;
                                }
                                p += (short)gMapWidth;
                                if (c != *p) {
                                    break;
                                }
                                y += 8;
                            }
                            p = sp;
                            x = C;
                            ox = f ? 3 : 7;
                            C = 6;
                            if (ox != 7) {
                                goto found;
                            }
                            if (!(kTileColumnMasks[p[1]][0] & 0x40)) {
                                goto found;
                            }
                            p++;
                            x += 8;
                            continue;
                        } else {
                            for (;;) {
                                C = x;
                                sp = p;
                                c ^= 1;
                                f = c & 1;
                                if (f) {
                                    p--;
                                    x -= 8;
                                }
                                p -= (short)gMapWidth;
                                if (c != *p) {
                                    break;
                                }
                                y -= 8;
                            }
                            p = sp;
                            x = C;
                            ox = f ? 0 : 4;
                            C = 0;
                            if (!(kTileColumnMasks[p[-(short)gMapWidth]][ox] & 0x80)) {
                                goto found;
                            }
                            p -= (short)gMapWidth;
                            y -= 8;
                            continue;
                        }
                    } else {
                        if ((dir & 3) == 2) {
                            for (;;) {
                                C = y;
                                sp = p;
                                c ^= 1;
                                if (c & 1) {
                                    p -= (short)gMapWidth;
                                    y -= 8;
                                }
                                p--;
                                if (c != *p) {
                                    break;
                                }
                                x -= 8;
                            }
                            p = sp;
                            y = C;
                            C = kTileTopRows[c ^ 1] & 7;
                            ox = 1;
                            if (C != 0) {
                                goto found;
                            }
                            q = p - (short)gMapWidth;
                            if (!(kTileColumnMasks[*q][1] & 0x80)) {
                                goto found;
                            }
                            p = q;
                            y -= 8;
                            continue;
                        } else {
                            for (;;) {
                                C = y;
                                sp = p;
                                c ^= 1;
                                f = c & 1;
                                if (!f) {
                                    p += (short)gMapWidth;
                                    y += 8;
                                }
                                p++;
                                if (c != *p) {
                                    break;
                                }
                                x += 8;
                            }
                            ox = 7;
                            p = sp;
                            y = C;
                            C = f ? 3 : 7;
                            if (!((kTileColumnMasks[p[1]][0] >> C) & 1)) {
                                goto found;
                            }
                            p++;
                            x += 8;
                            continue;
                        }
                    }
                } else {
                    C = kTileTopRows[c];
                    if (C != 0) {
                        if (!(c = p[1] & 0x1F)) {
                            goto found;
                        }
                        if (!((kTileColumnMasks[c][0] >> C) & 1)) {
                            goto found;
                        }
                        p++;
                        x += 8;
                        continue;
                    } else {
                        q = p - (short)gMapWidth;
                        C = 0;
                        if (!(*q & 0x1F) || !(kTileColumnMasks[*q & 0x1F][7] & 0x80)) {
                            if (!(c = p[1] & 0x1F)) {
                                goto found;
                            }
                            if (!(kTileColumnMasks[c][0] & 1)) {
                                goto found;
                            }
                            p++;
                            x += 8;
                            continue;
                        }
                    }
                }
                p = q;
                y -= 8;
                C = 7;
            } while ((gRopeStepBudget -= 3) > 0);
            return -1;
        case 2:
            do {
                b = *p;
                ox = 0;
                if (!(c = b & 0x1F)) {
                    goto found;
                }
                if ((b & 0x16) == 0x14) {
                    if (b & 8) {
                        if ((dir & 3) == 3) {
                            for (;;) {
                                C = x;
                                sp = p;
                                c ^= 1;
                                f = c & 1;
                                if (f) {
                                    p--;
                                    x -= 8;
                                }
                                p -= (short)gMapWidth;
                                if (c != *p) {
                                    break;
                                }
                                y -= 8;
                            }
                            p = sp;
                            x = C;
                            ox = f ? 0 : 4;
                            C = 1;
                            if (ox != 0) {
                                goto found;
                            }
                            if (!(kTileColumnMasks[p[-1]][7] & 2)) {
                                goto found;
                            }
                            p--;
                            x -= 8;
                            continue;
                        } else {
                            for (;;) {
                                C = x;
                                sp = p;
                                c ^= 1;
                                f = c & 1;
                                if (!f) {
                                    p++;
                                    x += 8;
                                }
                                p += (short)gMapWidth;
                                if (c != *p) {
                                    break;
                                }
                                y += 8;
                            }
                            p = sp;
                            x = C;
                            ox = f ? 3 : 7;
                            C = 7;
                            if (!(kTileColumnMasks[p[(short)gMapWidth]][ox] & 1)) {
                                goto found;
                            }
                            p += (short)gMapWidth;
                            y += 8;
                            continue;
                        }
                    } else {
                        if ((dir & 3) == 2) {
                            for (;;) {
                                C = y;
                                sp = p;
                                c ^= 1;
                                if (!(c & 1)) {
                                    p += (short)gMapWidth;
                                    y += 8;
                                }
                                p++;
                                if (c != *p) {
                                    break;
                                }
                                x += 8;
                            }
                            p = sp;
                            y = C;
                            C = kTileBottomRows[c ^ 1] & 7;
                            ox = 6;
                            if (C != 7) {
                                goto found;
                            }
                            q = p + (short)gMapWidth;
                            if (!(kTileColumnMasks[*q][6] & 1)) {
                                goto found;
                            }
                            p = q;
                            y += 8;
                            continue;
                        } else {
                            for (;;) {
                                C = y;
                                sp = p;
                                c ^= 1;
                                f = c & 1;
                                if (f) {
                                    p -= (short)gMapWidth;
                                    y -= 8;
                                }
                                p--;
                                if (c != *p) {
                                    break;
                                }
                                x -= 8;
                            }
                            ox = 0;
                            p = sp;
                            y = C;
                            C = f ? 0 : 4;
                            if (!((kTileColumnMasks[p[-1]][7] >> C) & 1)) {
                                goto found;
                            }
                            p--;
                            x -= 8;
                            continue;
                        }
                    }
                } else {
                    C = kTileBottomRows[c];
                    if (!(C & 0x80)) {
                        if (!(c = p[-1] & 0x1F)) {
                            goto found;
                        }
                        if (!((kTileColumnMasks[c][7] >> C) & 1)) {
                            goto found;
                        }
                        p--;
                        x -= 8;
                        continue;
                    } else {
                        q = p + (short)gMapWidth;
                        C = 7;
                        if (!(*q & 0x1F) || !(kTileColumnMasks[*q & 0x1F][0] & 1)) {
                            if (!(c = p[-1] & 0x1F)) {
                                goto found;
                            }
                            if (!(kTileColumnMasks[c][7] >> 7)) {
                                goto found;
                            }
                            p--;
                            x -= 8;
                            continue;
                        }
                    }
                }
                p = q;
                y += 8;
                C = 0;
            } while ((gRopeStepBudget -= 3) > 0);
            return -1;
        case 3:
            do {
                b = *p;
                ox = 0;
                if (!(c = b & 0x1F)) {
                    goto found;
                }
                if ((b & 0x16) == 0x10) {
                    if (b & 8) {
                        if ((dir & 3) == 3) {
                            for (;;) {
                                C = x;
                                sp = p;
                                c ^= 1;
                                f = c & 1;
                                if (f) {
                                    p--;
                                    x -= 8;
                                }
                                p += (short)gMapWidth;
                                if (c != *p) {
                                    break;
                                }
                                y += 8;
                            }
                            p = sp;
                            x = C;
                            ox = f ? 0 : 4;
                            C = 6;
                            if (ox != 0) {
                                goto found;
                            }
                            if (!(kTileColumnMasks[p[-1]][7] & 0x40)) {
                                goto found;
                            }
                            p--;
                            x -= 8;
                            continue;
                        } else {
                            for (;;) {
                                C = x;
                                sp = p;
                                c ^= 1;
                                f = c & 1;
                                if (!f) {
                                    p++;
                                    x += 8;
                                }
                                p -= (short)gMapWidth;
                                if (c != *p) {
                                    break;
                                }
                                y -= 8;
                            }
                            p = sp;
                            x = C;
                            ox = f ? 3 : 7;
                            C = 0;
                            if (!(kTileColumnMasks[p[-(short)gMapWidth]][ox] & 0x80)) {
                                goto found;
                            }
                            p -= (short)gMapWidth;
                            y -= 8;
                            continue;
                        }
                    } else {
                        if ((dir & 3) == 2) {
                            for (;;) {
                                C = y;
                                sp = p;
                                c ^= 1;
                                if (!(c & 1)) {
                                    p -= (short)gMapWidth;
                                    y -= 8;
                                }
                                p++;
                                if (c != *p) {
                                    break;
                                }
                                x += 8;
                            }
                            p = sp;
                            y = C;
                            C = kTileTopRows[c ^ 1] & 7;
                            ox = 6;
                            if (C != 0) {
                                goto found;
                            }
                            q = p - (short)gMapWidth;
                            if (!(kTileColumnMasks[*q][6] & 0x80)) {
                                goto found;
                            }
                            p = q;
                            y -= 8;
                            continue;
                        } else {
                            for (;;) {
                                C = y;
                                sp = p;
                                c ^= 1;
                                f = c & 1;
                                if (f) {
                                    p += (short)gMapWidth;
                                    y += 8;
                                }
                                p--;
                                if (c != *p) {
                                    break;
                                }
                                x -= 8;
                            }
                            ox = 0;
                            p = sp;
                            y = C;
                            C = f ? 7 : 3;
                            if (!((kTileColumnMasks[p[-1]][7] >> C) & 1)) {
                                goto found;
                            }
                            p--;
                            x -= 8;
                            continue;
                        }
                    }
                } else {
                    C = kTileTopRows[c];
                    if (C != 0) {
                        if (!(c = p[-1] & 0x1F)) {
                            goto found;
                        }
                        if (!((kTileColumnMasks[c][7] >> C) & 1)) {
                            goto found;
                        }
                        p--;
                        x -= 8;
                        continue;
                    } else {
                        q = p - (short)gMapWidth;
                        C = 0;
                        if (!(*q & 0x1F) || !(kTileColumnMasks[*q & 0x1F][0] & 0x80)) {
                            if (!(c = p[-1] & 0x1F)) {
                                goto found;
                            }
                            if (!(kTileColumnMasks[c][7] & 1)) {
                                goto found;
                            }
                            p--;
                            x -= 8;
                            continue;
                        }
                    }
                }
                p = q;
                y -= 8;
                C = 7;
            } while ((gRopeStepBudget -= 3) > 0);
            return -1;
        default:
            goto skip;
        }
    found:
        x = (x & ~7) | ox;
        y = (y & ~7) | C;
    skip:
        fl = (fl & ~0x1700) | ((*p & 0xE0) << 3);
        C = mode | (fl & 0x2000) >> 11;
        nx = x + kCornerOffsetX[C];
        ny = y + kCornerOffsetY[C];
        fl |= kCornerOffsetY[C] == 0 ? 0x1000 : 0;
        d1 = nx - s->x < 0 ? 8 : 0;
        d1 |= ny - s->y < 0 ? 4 : 0;
        A = dx = nx - s->x;
        B = dy = ny - s->y;
        d2 = dx <= 0 ? 8 : 0;
        d2 |= dy <= 0 ? 4 : 0;
        if (dx < 0) {
            A = -dx;
        }
        if (dy < 0) {
            B = -dy;
        }
        if (A >= B * 2) {
            d1 |= 2;
        }
        if (A * 2 < B) {
            d1 |= 3;
        }
        if (B * 2 < A) {
            d2 |= 2;
        }
        if (B >= A * 2) {
            d2 |= 3;
        }
        if (!(A | B) || dir == d1 || dir == d2) {
            break;
        }
        if (d1 != d2) {
            C = kRopeDirectionOrder[dir];
            t = C - kRopeDirectionOrder[d1];
            A = t & 0xF;
            if (t & 8) {
                A = 0x10 - A;
            }
            t = C - kRopeDirectionOrder[d2];
            B = t & 0xF;
            if (t & 8) {
                B = 0x10 - B;
            }
            if (A > B) {
                d1 = d2;
            }
        }
        dir = d1;
        if ((gRopeStepBudget -= 0x10) <= 0) {
            return -1;
        }
    }
    switch (mode) {
    case 0:
        C = (s->y - ny) - (nx - s->x);
        break;
    case 1:
        C = (ny - s->y) - (nx - s->x);
        break;
    case 2:
        C = (s->y - ny) + (nx - s->x);
        break;
    case 3:
        C = (ny - s->y) + (nx - s->x);
        break;
    }
    if (C >= 0) {
        C = (mode | (fl & 0x2000) >> 11) ^ 4;
        fl ^= 0x1000;
        nx = x + kCornerOffsetX[C];
        ny = y + kCornerOffsetY[C];
        if (s->unkC == nx && s->unkE == ny) {
            s->flags |= 0xC0;
        }
        fl &= ~0xC0;
    } else {
        fl = (fl & ~0x40) | 0x80;
    }
    out[0] = x;
    out[1] = y;
    out[2] = nx;
    out[3] = ny;
    out[4] = fl;
    return 0;
}


int RopeUpdate(Rope *o, int a)
{
    RSeg *base;
    RSeg *s;
    short px, py;
    short buf[4];
    short buf2[5];
    short n;
    short k; /* shift index, also the turn direction and the length sum */
    short i;
    short f;

    base = o->seg;
    if (!(o->unk6C & 0x8000)) {
        return 0;
    }
    gRopeStepBudget = 0x100;
    s = &base[o->unkA4];
    s[1].x = px = o->unk38;
    s[1].y = py = o->unk3A;
    if ((px - s[1].unk4) | (py - s[1].unk6)) {
        s[1].flags |= 0x4000;
    }
    if (RopeUpdateAnchors(o, a)) {
        return 1;
    }
    for (s = &o->seg[1]; s <= &base[o->unkA4];) {
        f = 1;
        if ((s->flags & 0x80C0) != 0x80C0 && MapTraceLine(s->x, s->y, s[1].x, s[1].y, buf)) {
            if (RopeFindCorner(o, s, buf, buf2)) {
                return 1;
            }
            k = o->unkA4;
            if (k >= 14) {
                return 1;
            }
            o->unkA4 = k + 1;
            k++;
            i = s - base;
            for (; k >= i; k--) {
                base[k + 1] = base[k];
            }
            s[1].unk4 = s->unk4;
            s[1].unk6 = s->unk6;
            s[1].flags = buf2[4] | 0xC000;
            s[1].unkB = buf[2];
            s[1].unkC = buf2[0];
            s[1].unkE = buf2[1];
            s[1].x = buf2[2];
            s[1].y = buf2[3];
        }
        if ((s->flags & 0x80C0) == 0x8080 && ((s->flags | s[1].flags) & 0x4000)) {
            switch ((((s->x - s->unkC) | (s->y - s->unkE)) & 4) | ((s->flags & 0x3000) >> 12)) {
            case 3:
            case 4:
                k = (s[1].y - s->y) - (s[1].x - s->x);
                break;
            case 0:
            case 7:
                k = (s->y - s[1].y) + (s[1].x - s->x);
                break;
            case 5:
            case 6:
                k = (s[1].y - s->y) + (s[1].x - s->x);
                break;
            default:
                k = (s->y - s[1].y) - (s[1].x - s->x);
                break;
            }
            if (k > 0) {
                k = o->unkA4;
                if (k >= 14) {
                    return 1;
                }
                o->unkA4 = k + 1;
                k++;
                i = s - base;
                for (; k >= i; k--) {
                    base[k + 1] = base[k];
                }
                s[1].unk4 = s->unk4;
                s[1].unk6 = s->unk6;
                s[1].unkC = s->unkC;
                s[1].unkE = s->unkE;
                s[1].unkB = s->unkB;
                s[1].flags = (s->flags & ~0x40C0) ^ 0x5000;
                s->flags = (s->flags & ~0x40C0) | 0xC0;
                if (s->flags & 0x2000) {
                    s[1].x = s->unkC + (s->y - s[1].unkE);
                    s[1].y = s[1].unkE - (s->x - s->unkC);
                } else {
                    s[1].x = s->unkC - (s->y - s->unkE);
                    s[1].y = s->unkE + (s->x - s->unkC);
                }
            }
        }
        if (s != &base[1] && (s->flags & 0x8000)) {
            if ((s[-1].flags | (s->flags | s[1].flags)) & 0x4000) {
                if ((s[-1].flags & 0x80C0) == 0x80C0) {
                    switch ((((s[-1].x - s[-1].unkC) | (s[-1].y - s[-1].unkE)) & 4) | ((s[-1].flags & 0x3000) >> 12)) {
                    case 3:
                    case 4:
                        k = (s[-1].y - s[1].y) + (s[1].x - s[-1].x);
                        break;
                    case 0:
                    case 7:
                        k = (s[1].y - s[-1].y) - (s[1].x - s[-1].x);
                        break;
                    case 5:
                    case 6:
                        k = (s[-1].y - s[1].y) - (s[1].x - s[-1].x);
                        break;
                    default:
                        k = (s[1].y - s[-1].y) + (s[1].x - s[-1].x);
                        break;
                    }
                } else {
                    k = (s->x - s[-1].x) * (s[1].y - s[-1].y) - (s->y - s[-1].y) * (s[1].x - s[-1].x);
                    if (!(s->flags & 0x2000)) {
                        k = -k;
                    }
                }
                if (k >= 0) {
                    k = s - base;
                    s[-1].flags &= ~0x40;
                    n = o->unkA4;
                    for (; k <= n; k++) {
                        base[k] = base[k + 1];
                    }
                    s--;
                    o->unkA4--;
                    f = 0;
                }
            }
        }
        if (f) {
            if ((s->flags | s[1].flags) & 0x4000) {
                if ((s->flags & 0x80C0) == 0x80C0) {
                    s->unkA = 1;
                } else {
                    s->unkA = MathLength2D(s[1].x - s->x, s[1].y - s->y);
                }
            }
            s++;
        }
        if ((gRopeStepBudget -= 8) <= 0) {
            return -1;
        }
    }
    s = &base[o->unkA4];
    k = 0;
    s[1].unk4 = s[1].x;
    s[1].unk6 = s[1].y;
    s[1].flags &= ~0x4030;
    for (; s > base; s--) {
        s->unk4 = s->x;
        s->unk6 = s->y;
        s->flags &= ~0x4030;
        k += s->unkA;
    }
    o->unk98 = k;
    base->unk4 = base->x;
    base->unk6 = base->y;
    base->unkA = 12;
    base->flags &= ~0x4000;
    return 0;
}

int RopeSegmentSide(Seg *s, int x, int y)
{
    short yy;
    short px;
    short py;
    short idx;
    int a;
    int b;
    int r;

    px = x;
    py = y;
    yy = y;
    if ((u16)py >= (u16)gMapPixelHeight) {
        if (py < 0) {
            yy = 0;
        } else {
            yy = gMapPixelHeight - 1;
        }
    }
    idx = gMapWidth * (yy >> 3) + ((short)x >> 3);
    if (gMapShapes[idx]) {
        py -= gTileAttrMoveY[gMapAttrs[idx]];
    }
    a = (py - s->y0) * (s->x1 - s->x0);
    b = (px - s->x0) * (s->y1 - s->y0);
    r = 0;
    if (a - b < 0) {
        r = -1;
    }
    return r;
}

/* The hit code is written out per probe; cross-jumping merges the two tails. */
short RopeProbeLure(u16 *p, short ang, short *out)
{
    short tmp[4];
    short dx[5] = { 1, 0, -1, 0, 1 };
    short dy[5] = { 0, 1, 0, -1, 0 };
    short a;
    short k;
    int r;
    short x, y;

    if (out == NULL) {
        out = tmp;
    }
    a = ang >> 2;
    x = p[0] + kLureOffsets[a & 0x3F][0];
    y = p[1] + kLureOffsets[a & 0x3F][1];
    if ((u16)x >= gMapPixelWidth) {
        out[0] = x;
        out[1] = y;
        return -1;
    }
    if (MapTraceLine(p[0], p[1], x, y, out)) {
        return out[2] | 0x8000;
    }
    k = (a & 0x30) >> 4;
    r = MapTestPoint(x + dx[k], y + dy[k]);
    if (r) {
        out[0] = x + dx[k];
        out[1] = y + dy[k];
        return r;
    }
    if (a & 0xF) {
        r = MapTestPoint(x + dx[k + 1], y + dy[k + 1]);
        if (r) {
            out[0] = x + dx[k + 1];
            out[1] = y + dy[k + 1];
            return r;
        }
    }
    return 0;
}


INCLUDE_RODATA("asm/nonmatchings/code_8001D0F8", D_80010560);

/* Unit step per lift direction (0, 2, 4, 6 -> index 0-3). Const: the compiler
 * keeps the loaded value across the MapTestPoint call. */
const short kDiagonalStepX[4];
const short kDiagonalStepY[4];
extern short gRopeStepBudget_abs; /* = gRopeStepBudget, see RopeUpdateAnchors */
extern short gTileAttrMoveX[];
extern short gTileAttrBeltSpeed[];

#define ABS(x) ((x) >= 0 ? (x) : -(x))

/* step that moves a point out of the tile it hit: back to where it came
 * from, or along the slope of the tile if it did not move */
#define PUSH_DIR(d, p, hit)                                           \
    d = (p)->y - gTileAttrMoveY[(hit) & 0xFF] - (p)->unk6;                \
    if (d != 0) {                                                     \
        d = d >= 0 ? -1 : 1;                                          \
    } else {                                                          \
        d = (short)gTileAttrMoveY[(hit) & 0xFF] >= 0 ? -1 : 1;            \
    }

/* Rope collision resolver. Lifts segment 0 off the wall it hangs on and pushes
 * every other segment out of the tiles (or drops it when its corner is gone).
 * Then, in state 0x8000 of o->unk6C, it places s[1] from the arm angle or moves
 * s to fit s[1]; otherwise it turns the arm towards s[2] by at most 12 (further
 * only to get out of a tile) and places s[1] at its end. Returns 0, 1 when
 * stuck, or -1 when the step budget gRopeStepBudget runs out.
 * Inferred from the target:
 * - three locals have a second, unrelated use: d ($s2) push step, then shift
 *   index; n ($s1) tries left, then last segment; k ($s4) loop counter, then new
 *   arm angle. The second use crosses no call, yet the target keeps it in the
 *   same saved register; a variable of its own gets a caller-saved one.
 * - hit is compared as u16 with 0xFFFF, k in the loop below it with -1.
 * - MathAtan2 has no declaration here: its real prototype (short parameters
 *   and result) does not match, so it was probably called undeclared.
 * - the budget is read and written with lui here but through $gp in the rest of
 *   the file. gRopeStepBudget_abs is our second name for it, only to get that; how the
 *   original did it is unknown. */
int RopeUpdateAnchors(Rope *o, short a)
{
    RSeg *s;
    short buf[4];
    int f;
    short r;
    short d; /* push direction, also the shift index */
    short k; /* counter, also the new arm angle */
    short n; /* tries left, last segment */
    short x0, y0, x1, y1, x2, y2;
    short dx, dy;
    short st;
    short lim;
    short ang;
    short step;
    short hit;
    short bits; /* new flags for segment 0 */
    u16 c;

    s = o->seg;
    o->unk6C &= ~0x400;
    if (o->unk7C == 0) {
        if ((o->unk6C & 0xE000) >= 0xC000 || ((o->unk6C & 0xE000) == 0x8000 && (a & 0x8000))) {
            r = s->unkB;
            if (r != 0) {
                d = gTileAttrMoveY[r & 0xFF];
                if (MapTestPoint(s->unkC, s->unkE + d)) {
                    o->unk6C |= 0x400;
                    s->y += d;
                    s->unkE += d;
                    s->flags |= 0x4000;
                }
            }
            r = MapTestPoint(s->x, s->y);
            if (r) {
                PUSH_DIR(d, s, r);
                n = 8;
                do {
                    s->y += d;
                    s->unkE += d;
                    if (!MapTestPoint(s->x, s->y)) {
                        break;
                    }
                } while (--n);
                if (n == 0) {
                    return 1;
                }
                r = MapTestPoint(s->unkC, s->unkE);
                if (r == 0) {
                    int m;

                    s->unkC = s->x;
                    s->unkE = s->y - d;
                    m = o->unk6C & 0xFFF8;
                    if (d >= 0) {
                        o->unk6C = m | 6;
                    } else {
                        o->unk6C = m | 2;
                    }
                }
                goto set_b;
            }
            r = MapTestPoint(s->unkC, s->unkE);
            if (r) {
                goto set_b;
            }
            r = MapTestPoint(s->unkC, s->unkE + 1);
            if (r) {
                if (MapTestPoint(s->x, s->y + 1)) {
                    goto release;
                }
                s->unkB = r;
                s->y += 1;
                s->unkE += 1;
                goto probe;
            }
            r = MapTestPoint(s->unkC, s->unkE - 1);
            if (r) {
                if (MapTestPoint(s->x, s->y - 1)) {
                    goto release;
                }
                s->unkB = r;
                s->y -= 1;
                s->unkE -= 1;
                goto probe;
            }
            d = gTileAttrMoveY[s->unkB];
            if (d == 0) {
                goto release;
            }
            r = MapTestPoint(s->unkC, s->unkE + d * 2);
            if (r && !MapTestPoint(s->x, s->y + d * 2)) {
                s->unkB = r;
                s->y += d * 2;
                s->unkE += d * 2;
                goto probe;
            }
            r = MapTestPoint(s->x, s->y + d * 2);
            if (r && !MapTestPoint(s->x, s->y + d)) {
                int m;

                s->y += d;
                s->unkC = s->x;
                s->unkE = s->y + d;
                m = o->unk6C & 0xFF00;
                if (d >= 0) {
                    o->unk6C = m | 2;
                } else {
                    o->unk6C = m | 6;
                }
                goto set_b;
            }
        release:
            o->unk6C &= 0x9FFF;
            a = (u8)s->flags << 2;
            goto probe;
        set_b:
            s->unkB = r;
        probe:
            if (gTileAttrMoveX[s->unkB] != 0) {
                u16 mode = o->unk6C;

                if (mode & 1) {
                    if (MapTestPoint(s->x + kDiagonalStepX[(mode & 6) >> 1], s->y + kDiagonalStepY[(mode & 6) >> 1])) {
                        s->unkC = s->x + kDiagonalStepX[(mode & 6) >> 1];
                        s->unkE = s->y + kDiagonalStepY[(mode & 6) >> 1];
                    } else {
                        s->x += kDiagonalStepX[(mode & 6) >> 1];
                        s->y += kDiagonalStepY[(mode & 6) >> 1];
                    }
                } else {
                    k = gTileAttrMoveX[s->unkB];
                    switch (mode & 6) {
                    case 0:
                    default:
                        dx = 1;
                        dy = 0;
                        x0 = s->unkC;
                        y0 = s->unkE - k;
                        break;
                    case 2:
                        dx = 0;
                        dy = 1;
                        x0 = s->unkC + k;
                        y0 = s->unkE;
                        break;
                    case 4:
                        dx = -1;
                        dy = 0;
                        x0 = s->unkC;
                        y0 = s->unkE + k;
                        break;
                    case 6:
                        dx = 0;
                        dy = -1;
                        x0 = s->unkC - k;
                        y0 = s->unkE;
                        break;
                    }
                    if ((u16)x0 < gMapPixelWidth) {
                        if ((u16)y0 >= (u16)gMapPixelHeight) {
                            o->unk6C = (o->unk6C & 0x9FFF) | 0x100;
                            a = (u8)s->flags << 2;
                        } else if (MapTestPoint(x0, y0)) {
                            x1 = x0 - dx;
                            y1 = y0 - dy;
                            if (MapTestPoint(x1, y1)) {
                                x2 = x1 - dx;
                                y2 = y1 - dy;
                                k = MapTestPoint(x2, y2);
                                if (k) {
                                    if (gTileAttrBeltSpeed[k & 0xFF] != 0 &&
                                        (gTileAttrBeltSpeed[k & 0xFF] ^ gTileAttrBeltSpeed[s->unkB]) >= 0) {
                                        s->unkC = x1;
                                        s->unkE = y1;
                                        s->flags ^= 0x1000;
                                    }
                                } else {
                                    s->x = x2;
                                    s->y = y2;
                                    s->unkC = x1;
                                    s->unkE = y1;
                                }
                            } else {
                                s->x = x1;
                                s->y = y1;
                                s->unkC = x0;
                                s->unkE = y0;
                            }
                        } else {
                            x2 = x0 + dx;
                            y2 = y0 + dy;
                            if (MapTestPoint(x2, y2)) {
                                s->x = x0;
                                s->y = y0;
                                s->unkC = x2;
                                s->unkE = y2;
                            } else {
                                s->x = x0;
                                s->y = y0;
                                s->flags ^= 0x1000;
                            }
                        }
                    }
                }
                k = (s->unkE - s->y) & 3;
                if (k == 0) {
                    k = (s->unkC - s->x) & 2;
                }
                s->unkB = MapTestPoint(s->unkC, s->unkE);
                o->unk6C = (o->unk6C & 0xFFF8) | (k << 1) | 0x400;
                if (s->x != s->unk4 || s->y != s->unk6) {
                    s->flags |= 0x4000;
                }
            }
        }
    }

    for (k = o->unkA4; k > 0; k--) {
        if (!((s + k)->flags & 0x8000)) {
            continue;
        }
        if (((s + k - 1)->flags & 0x80C0) == 0x80C0) {
            k--;
            d = gTileAttrMoveY[(s + k)->unkB];
            if (d != 0 && ((((s + k)->y - (s + k)->unkE) + ((s + k + 1)->y - (s + k + 1)->unkE)) ^ d) & 0x8000) {
                (s + k)->y += d;
                (s + k + 1)->y += d;
                (s + k + 1)->unkE = (s + k)->unkE += d;
                (s + k)->flags |= 0x4000;
                (s + k + 1)->flags |= 0x4000;
            }
            r = MapTestPoint((s + k)->x, (s + k)->y);
            if (r || (r = MapTestPoint((s + k + 1)->x, (s + k + 1)->y))) {
                PUSH_DIR(d, s + k, r);
                do {
                    (s + k)->y += d;
                    (s + k + 1)->y += d;
                    (s + k + 1)->unkE = (s + k)->unkE += d;
                    (s + k)->flags |= 0x4000;
                    (s + k + 1)->flags |= 0x4000;
                    if ((gRopeStepBudget_abs -= 4) <= 0) {
                        return -1;
                    }
                } while (MapTestPoint((s + k)->x, (s + k)->y) || MapTestPoint((s + k + 1)->x, (s + k + 1)->y));
            }
            r = MapTestPoint((s + k)->unkC, (s + k)->unkE);
            if (r == 0) {
                n = o->unkA4 -= 2;
                (s + k)->x = (s + k + 2)->x;
                (s + k)->y = (s + k + 2)->y;
                (s + k)->unk4 = (s + k + 1)->unk4;
                (s + k)->unk6 = (s + k + 1)->unk6;
                (s + k)->flags = ((s + k + 2)->flags & 0xFFCF) | (((s + k)->flags & 0x2000) ? 0x30 : 0x20);
                (s + k)->unkB = (s + k + 2)->unkB;
                (s + k)->unkA = (s + k + 2)->unkA;
                (s + k)->unkC = (s + k + 2)->unkC;
                (s + k)->unkE = (s + k + 2)->unkE;
                for (d = k + 1; d <= n + 1; d++) {
                    *(s + d) = *(s + d + 2);
                }
            } else {
                (s + k)->unkB = (s + k + 1)->unkB = r;
            }
        } else {
            d = gTileAttrMoveY[(s + k)->unkB];
            if (d != 0 && ((s + k)->y == (s + k)->unkE || (((s + k)->y - (s + k)->unkE) ^ d) & 0x8000)) {
                (s + k)->y += d;
                (s + k)->unkE += d;
                (s + k)->flags |= 0x4000;
            }
            r = MapTestPoint((s + k)->x, (s + k)->y);
            if (r) {
                PUSH_DIR(d, s + k, r);
                do {
                    (s + k)->y += d;
                    (s + k)->unkE += d;
                    (s + k)->flags |= 0x4000;
                    if ((gRopeStepBudget_abs -= 4) <= 0) {
                        return -1;
                    }
                } while (MapTestPoint((s + k)->x, (s + k)->y));
            }
            r = MapTestPoint((s + k)->unkC, (s + k)->unkE);
            if (r == 0) {
                n = o->unkA4 -= 1;
                (s + k)->x = (s + k + 1)->x;
                (s + k)->y = (s + k + 1)->y;
                (s + k)->unk4 = (s + k + 1)->unk4;
                (s + k)->unk6 = (s + k + 1)->unk6;
                (s + k)->flags = ((s + k + 1)->flags & 0xFFCF) | (((s + k)->flags & 0x2000) ? 0x30 : 0x20);
                (s + k)->unkB = (s + k + 1)->unkB;
                (s + k)->unkA = (s + k + 1)->unkA;
                (s + k)->unkC = (s + k + 1)->unkC;
                (s + k)->unkE = (s + k + 1)->unkE;
                for (d = k + 1; d <= n + 1; d++) {
                    *(s + d) = *(s + d + 1);
                }
            } else {
                (s + k)->unkB = r;
            }
        }
    }

    if ((o->unk6C & 0xE000) == 0x8000) {
        if (a & 0x8000) {
            k = 0;
            do {
                if (!RopeProbeLure((u16 *)s, s->flags + k, buf)) {
                    break;
                }
                if (k >= 0) {
                    k = -k - 4;
                } else {
                    k = -k;
                }
            } while (k != 0x80);
            if (k != 0x80) {
                ang = s->flags + k;
                f = ang & 0xFC;
                s->flags = f | (s->flags & 0x5F00);
                s[1].x = s->x + kLureOffsets[f >> 2][0];
                s[1].y = s->y + kLureOffsets[f >> 2][1];
                s[1].flags |= 0x4000;
                return 0;
            }
            a = (u8)s->flags << 2;
            if (a & 0x8000) {
                goto stuck;
            }
        }
        x0 = s[1].x;
        y0 = s[1].y;
        if (MapTestPoint(x0, y0)) {
            if (RopeSegmentSide((Seg *)&s[1], x0, y0)) {
                dx = s[1].unk6 - s[2].unk6;
                dy = s[2].unk4 - s[1].unk4;
            } else {
                dx = s[2].unk6 - s[1].unk6;
                dy = s[1].unk4 - s[2].unk4;
            }
            if (ABS(dx) >= ABS(dy)) {
                dx = dx >= 0 ? 1 : -1;
                dy = 0;
            } else {
                dx = 0;
                dy = dy >= 0 ? 1 : -1;
            }
            for (k = 0; k < 16; k++) {
                x1 = x0 += dx;
                y1 = y0 += dy;
                if (!MapTestPoint(x1, y1)) {
                    break;
                }
            }
            if (k >= 16) {
                return 1;
            }
            s[1].x = x1;
            s[1].y = y1;
        }
        k = ((a + 8) >> 2) & 0xFC;
        c = s->flags;
        if ((c & 0xFC) == k) {
            short t = k - c;

            if (((t + 0x20) & 0xFC) > 0x40) {
                k = ((t & 0x80) ? c + 0x20 : c - 0x20) & 0xFC;
            }
        }
        s->flags = k | (s->flags & 0x5F00);
        s->x = s[1].x - kLureOffsets[k >> 2][0];
        s->y = s[1].y - kLureOffsets[k >> 2][1];
        return 0;
    }

    f = MathAtan2(s[2].x - s->x, s[2].y - s->y);
    bits = 0;
    ang = s->flags & 0xFC;
    st = ang - (((f - 0xF8) >> 2) & 0xFC);
    if (st & 0x80) {
        lim = -st & 0xFC;
    } else {
        lim = st & 0xFC;
    }
    if (lim > 12) {
        lim = 12;
        st = (st & 0x80) ? -12 : 12;
    }
    hit = RopeProbeLure((u16 *)s, ang, buf);
    if (hit) {
        short w, t;

        step = RopeSegmentSideInline(s, buf[0], buf[1]) < 0 ? -4 : 4;
        if ((step ^ st) & 0x8000) {
            lim = 0;
        }
        w = (u16)hit == 0xFFFF ? 0 : gTileAttrMoveY[hit & 0xFF];
        for (;;) {
            lim -= 4;
            ang -= step;
            k = RopeProbeLure((u16 *)s, ang, buf);
            if (k == 0) {
                break;
            }
            t = k == -1 ? 0 : gTileAttrMoveY[k & 0xFF];
            if (lim < -0x100 || t != w) {
                o->unk6C = (o->unk6C & 0x9FFF) | 0x200;
                return 1;
            }
        }
        bits = step >= 0 ? -0x6000 : -0x8000;
    }
    if (lim > 0) {
        ang -= st;
        if (RopeProbeLure((u16 *)s, ang, NULL)) {
            st = (st & 0x80) ? -4 : 4;
            for (k = 0; k < 0x40; k++) {
                ang += st;
                if (!RopeProbeLure((u16 *)s, ang, NULL)) {
                    break;
                }
            }
            if (k == 0x40) {
                goto stuck;
            }
            bits = st >= 0 ? -0x6000 : -0x8000;
        }
    }
    f = ang & 0xFC;
    s->flags = bits | (f | (s->flags & 0x5F00));
    s[1].x = s->x + kLureOffsets[f >> 2][0];
    s[1].y = s->y + kLureOffsets[f >> 2][1];
    s[1].flags |= 0x4000;
    return 0;
stuck:
    return 1;
}

int RopeSegmentSideUnused(Seg *s, int x, int y)
{
    short yy;
    short px;
    short py;
    short idx;
    int a;
    int b;
    int r;

    px = x;
    py = y;
    yy = y;
    if ((u16)py >= (u16)gMapPixelHeight) {
        if (py < 0) {
            yy = 0;
        } else {
            yy = gMapPixelHeight - 1;
        }
    }
    idx = gMapWidth * (yy >> 3) + ((short)x >> 3);
    if (gMapShapes[idx]) {
        py -= gTileAttrMoveY[gMapAttrs[idx]];
    }
    a = (py - s->y0) * (s->x1 - s->x0);
    b = (px - s->x0) * (s->y1 - s->y0);
    r = 0;
    if (a - b < 0) {
        r = -1;
    }
    return r;
}

u16 gMapHeight;
u8 *gMapShapesBuffer;
u8 *gMapAttrsBuffer;
u8 *gMapShapesBelow;
u8 *gMapShapesAbove;

/* Line-of-sight tile walk; dx doubles as the step counter. */
short MapTraceLine(short x0, short y0, short x1, short y1, short *out)
{
    short fx, fy;
    short cx, cy;
    short sx, sy;
    short dx, dy;
    short stride;
    short err;
    short maj, mn;
    int mask;
    short flag;
    u8 *p;
    u8 *q;

    if ((u16)x0 >= gMapPixelWidth || (u16)x1 >= gMapPixelWidth) {
        return 0;
    }
    cx = x0 >> 3;
    cy = y0 >> 3;
    fx = x0 & 7;
    fy = y0 & 7;
    if ((u16)cy >= gMapHeight) {
        if (cy < 0) {
            p = gMapShapesAbove + cx;
        } else {
            p = gMapShapesBelow + cx;
        }
    } else {
        p = gMapShapes + cy * (short)gMapWidth + cx;
    }
    if (x0 <= x1) {
        sx = 1;
        dx = x1 - x0;
    } else {
        sx = -1;
        dx = x0 - x1;
    }
    if (y0 <= y1) {
        sy = 1;
        stride = gMapWidth;
        dy = y1 - y0;
    } else {
        sy = -1;
        dy = y0 - y1;
        stride = -gMapWidth;
    }
    if (dx > dy) {
        mn = dy;
        maj = dx;
        err = maj / 2;
        mask = 1 << fy;
        flag = 0;
        q = &kTileColumnMasks[*p][fx];
        for (dx = maj + 1; dx != 0; dx--) {
            if (*q & mask) {
                out[0] = fx + cx * 8;
                out[1] = fy + cy * 8;
                out[2] = p[gMapAttrsBuffer - gMapShapesBuffer] | (*p << 8);
                return 1;
            }
            err -= mn;
            if (err < 0) {
                err += maj;
                fy += sy;
                if ((u16)fy >= 8) {
                    fy &= 7;
                    cy += sy;
                    p += stride;
                    if ((u16)cy >= gMapHeight) {
                        if (cy < 0) {
                            p = gMapShapesAbove + cx;
                        } else {
                            p = gMapShapesBelow + cx;
                        }
                    }
                    flag = 1;
                }
                mask = 1 << fy;
            }
            fx += sx;
            if ((u16)fx >= 8) {
                fx &= 7;
                cx += sx;
                p += sx;
                flag = 1;
            } else {
                q += sx;
            }
            if (flag) {
                flag = 0;
                q = &kTileColumnMasks[*p][fx];
            }
        }
        return 0;
    } else {
        mn = dx;
        maj = dy;
        err = maj / 2;
        mask = 1 << fy;
        flag = 0;
        q = &kTileColumnMasks[*p][fx];
        for (dx = maj + 1; dx != 0; dx--) {
            if (*q & mask) {
                out[0] = fx + cx * 8;
                out[1] = fy + cy * 8;
                out[2] = p[gMapAttrsBuffer - gMapShapesBuffer] | (*p << 8);
                return 1;
            }
            err -= mn;
            if (err < 0) {
                err += maj;
                fx += sx;
                if ((u16)fx >= 8) {
                    fx &= 7;
                    cx += sx;
                    p += sx;
                    flag = 1;
                } else {
                    q += sx;
                }
            }
            fy += sy;
            if ((u16)fy >= 8) {
                fy &= 7;
                cy += sy;
                p += stride;
                if ((u16)cy >= gMapHeight) {
                    if (cy < 0) {
                        p = gMapShapesAbove + cx;
                    } else {
                        p = gMapShapesBelow + cx;
                    }
                }
                flag = 1;
            }
            mask = 1 << fy;
            if (flag) {
                flag = 0;
                q = &kTileColumnMasks[*p][fx];
            }
        }
    }
    return 0;
}

void MapDrawInit(void)
{
    short i;
    short m;

    gCameraRatioY = 0;
    gCameraRatioX = 0;
    for (i = 0; i < 0xC00; i++) {
        gMapFrontCells[i].tp = 0;
    }
    for (i = 0; i < 0xF08; i++) {
        gMapBackCells[i].tp = 0;
    }
    for (i = 0; i < 0xFF; i++) {
        gMapCluts[i] = GetClut((i & 0xF) << 4, (i & 0xF0) / 16 + 0x1E2);
    }
    for (i = 0; i < 0xFF; i++) {
        m = ((i >> 6) & 3) - 1;
        if (m < 0) {
            m = 0;
        }
        SetDrawMode(&gMapDrawModes[i], 0, 0,
                      GetTPage(m, 0, ((i & 0x3E) << 5) + 0x200, (i & 1) << 8), 0);
    }
}

void BackgroundLoad(short id)
{
    RECT r;
    int *tim;
    u8 *pix;
    u8 *row;
    short i;
    Prim20 *t;

    if (id >= 0) {
        tim = FileLoad(kBackgroundFiles[id], 0);
        r.x = 0;
        r.y = 0x1E1;
        r.w = 0x100;
        r.h = 1;
        LoadImage(&r, tim + 5);
        pix = (u8 *)(tim + 5);
        if (tim[1] & 8) {
            pix = (u8 *)((tim[2] / 4) * 4 + (int)tim + 0x14);
        }
        for (i = 0; i < 0xE0; i++) {
            row = pix + i * 320;
            r.x = 0x180;
            r.y = i;
            r.w = 0x80;
            r.h = 1;
            LoadImage(&r, row);
            r.x = 0x180;
            r.y = i + 0x100;
            r.w = 0x20;
            r.h = 1;
            LoadImage(&r, row + 0x100);
        }
        DrawSync(0);
        FileRelease(tim);
    }
    for (i = 0; i < 2; i++) {
        SetDrawMode(&gBackgroundLeftModes[i], 0, 0, GetTPage(1, 0, 0x180, 0), 0);
        gBackgroundLeftSprites[i].len = 4;
        gBackgroundLeftSprites[i].code = 0x64;
        SetShadeTex(&gBackgroundLeftSprites[i], 1);
        SetSemiTrans(&gBackgroundLeftSprites[i], 0);
        gBackgroundLeftSprites[i].u0 = 0;
        gBackgroundLeftSprites[i].v0 = 0;
        gBackgroundLeftSprites[i].w = 0x100;
        gBackgroundLeftSprites[i].h = 0xE0;
        gBackgroundLeftSprites[i].x0 = 0;
        gBackgroundLeftSprites[i].y0 = 0;
        gBackgroundLeftSprites[i].clut = GetClut(0, 0x1E1);
        SetDrawMode(&gBackgroundRightModes[i], 0, 0, GetTPage(1, 0, 0x180, 0x100), 0);
        t = &gBackgroundRightSprites[i];
        t->len = 4;
        t->code = 0x64;
        SetShadeTex(t, 1);
        SetSemiTrans(t, 0);
        t->u0 = 0;
        t->v0 = 0;
        t->w = 0x40;
        t->h = 0xE0;
        t->x0 = 0x100;
        t->y0 = 0;
        t->clut = GetClut(0, 0x1E1);
    }
}

void MapLoadLayers(s16 *h)
{
    short i;
    Byte4 *src;
    s16 *q;
    int lim;
    u16 w, ht;
    s16 *d;

    w = h[1];
    ht = h[2];
    gMapFrontWidth = w;
    gMapFrontHeight = ht;
    gMapBackWidth = w + 4;
    gMapBackHeight = ht + 2;
    src = (Byte4 *)(h + (h[0] + 1));
    for (i = 0; i < gMapFrontWidth * gMapFrontHeight; i++) {
        gMapFrontCells[i] = *src++;
    }
    for (i = 0; i < gMapBackWidth * gMapBackHeight; i++) {
        gMapBackCells[i] = *src++;
    }
    lim = (gMapFrontWidth << 4) - 0x140;
    gCameraX = (lim * gCameraRatioX) / 4096;
    if (lim < gCameraX) {
        gCameraX = lim;
    }
    if (gCameraX < 0) {
        gCameraX = 0;
    }
    lim = (gMapFrontHeight << 4) - 0xE0;
    gCameraY = (lim * gCameraRatioY) / 4096;
    if (lim < gCameraY) {
        gCameraY = lim;
    }
    if (gCameraY < 0) {
        gCameraX = 0;
    }
    if (h[3] >= 0x6000) {
        FatalError();
    }
    q = (s16 *)((Byte4 *)(h + (h[0] + 1)) + h[1] * h[2] + (h[1] + 4) * (h[2] + 2)) + h[1] * h[2] * 4;
    d = gMapPolys;
    for (i = 0; i < h[3]; i++) {
        *d++ = *q++;
    }
    *d = 0;
}

void CameraFollowPlayer(void)
{
    short t;
    short d;

    t = gPlayer.unk38 - gCameraX;
    d = t - 0x80;
    if ((u16)d > 0x40) {
        if (d >= 0) {
            d = t - 0xC0;
            if (d > 7) {
                d = 7;
            }
        } else if (d < -7) {
            d = -7;
        }
        gCameraX += d;
        if (gCameraX < 0) {
            gCameraX = 0;
        }
        if (gCameraX > (short)gMapPixelWidth - 0x140) {
            gCameraX = gMapPixelWidth - 0x140;
        }
    }
    t = gPlayer.unk3A - gCameraY;
    d = t - 0x60;
    if ((u16)d > 0x20) {
        if (d >= 0) {
            d = t - 0x80;
            if (d > 6) {
                d = 6;
            }
        } else if (d < -6) {
            d = -6;
        }
        gCameraY += d;
        if (gCameraY < 0) {
            gCameraY = 0;
        }
        if (gCameraY > gMapPixelHeight - 0xE0) {
            gCameraY = gMapPixelHeight - 0xE0;
        }
    }
}

void *MapBuildFrontTiles(short cx, short cy, Byte4 *map, void *buf)
{
    Sprt16 s;
    u32 prev;
    u8 cur;
    short ty, row, j, xs, col0;
    short x, c, i;
    Byte4 *line;
    Byte4 *e;

    SetSprt16(&s);
    SetShadeTex(&s, 1);
    SetSemiTrans(&s, 0);
    prev = 0x80FFFFFF;
    cur = 0;
    ty = -(cy & 0xF);
    row = cy >> 4;
    j = 0;
    xs = -(cx & 0xF);
    col0 = cx >> 4;
    do {
        x = xs;
        c = col0;
        i = 0;
        s.y0 = ty;
        line = &map[row * gMapFrontWidth];
        do {
            e = &line[c];
            if (e->tp) {
                s.x0 = x;
                s.uv = e->uv;
                s.clut = gMapCluts[e->clut];
                if (cur != e->tp) {
                    if (cur) {
                        *(Prim12 *)buf = gMapDrawModes[cur];
                        ((Prim12 *)buf)->tag = prev ^ 0x83000000;
                        prev = (u32)buf;
                        buf = (Prim12 *)buf + 1;
                    }
                    cur = e->tp;
                }
                s.tag = prev ^ 0x84000000;
                prev = (u32)buf;
                *(Sprt16 *)buf = s;
                buf = (Sprt16 *)buf + 1;
            }
            c++;
            x += 16;
            i++;
        } while (i < 21);
        row++;
        if (row >= gMapFrontHeight) {
            break;
        }
        j++;
        ty += 16;
    } while (j < 15);
    if (cur == 0) {
        *(Prim12 *)buf = gMapDrawModes[0];
        ((Prim12 *)buf)->tag = prev ^ 0x83000000;
        prev = (u32)buf;
        buf = (Prim12 *)buf + 1;
    }
    *(Prim12 *)buf = gMapDrawModes[cur];
    ((Prim12 *)buf)->tag = prev ^ 0x83000000;
    ((u32 *)buf)[3] = -1;
    return buf;
}

void *MapBuildBackTiles(short cx, short cy, Byte4 *map, void *buf)
{
    Sprt s;
    u32 prev;
    u8 cur;
    short ty, row, j, xs, col0;
    short x, c, i;
    Byte4 *line;
    Byte4 *e;

    SetSprt(&s);
    SetShadeTex(&s, 1);
    SetSemiTrans(&s, 0);
    prev = 0x80FFFFFF;
    cur = 0;
    j = 0;
    s.w = 14;
    s.h = 14;
    xs = -(cx % 14);
    col0 = cx / 14;
    ty = -(cy % 14);
    row = cy / 14;
    do {
        x = xs;
        c = col0;
        i = 0;
        s.y0 = ty;
        line = &map[row * gMapBackWidth];
        do {
            e = &line[c];
            if (e->tp) {
                s.x0 = x;
                s.uv = e->uv;
                s.clut = gMapCluts[e->clut];
                if (cur != e->tp) {
                    if (cur) {
                        *(Prim12 *)buf = gMapDrawModes[cur];
                        ((Prim12 *)buf)->tag = prev ^ 0x83000000;
                        prev = (u32)buf;
                        buf = (Prim12 *)buf + 1;
                    }
                    cur = e->tp;
                }
                s.tag = prev ^ 0x85000000;
                prev = (u32)buf;
                *(Sprt *)buf = s;
                buf = (Sprt *)buf + 1;
            }
            c++;
            x += 14;
            i++;
        } while (i < 24);
        row++;
        if (row >= gMapBackHeight) {
            break;
        }
        j++;
        ty += 14;
    } while (j < 17);
    if (cur == 0) {
        *(Prim12 *)buf = gMapDrawModes[0];
        ((Prim12 *)buf)->tag = prev ^ 0x83000000;
        prev = (u32)buf;
        buf = (Prim12 *)buf + 1;
    }
    *(Prim12 *)buf = gMapDrawModes[cur];
    ((Prim12 *)buf)->tag = prev ^ 0x83000000;
    ((u32 *)buf)[3] = -1;
    return buf;
}

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1;
} PolyFT3;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad2;
} PolyFT4;

typedef struct {
    Prim12 dm;
    Sprt sp;
} BgSprt;

typedef struct {
    short type;
    short size; /* extra prim data, in shorts */
    short x0, y0, x1, y1;
    u8 v[4];
    u8 ot;
    u8 mode;
    u8 pad12[2];
    union {
        BgSprt s;
        PolyFT3 f3;
        PolyFT4 f4;
    } p;
} BgEnt;

extern short gCameraXByDepth[];
extern short gCameraYByDepth[];
extern short gMapPolyPackets[][0x1000];
void AddPrim(void *, void *); /* AddPrim */

void MapDrawPolys(void)
{
    short i; /* loop index, then the facing test value */
    BgEnt *e;
    short n;
    void *p;
    int ot;
    int mode;
    int a, b, c, w;
    short k;
    int cx, cy;

    cx = gCameraX + 0xA0;
    cy = gCameraY + 0x70;
    for (i = 0; i < 0x41; i++) {
        gCameraXByDepth[i] = (cx * (i + 0x20)) / 64;
        gCameraYByDepth[i] = (cy * (i + 0x20)) / 64;
    }
    e = (BgEnt *)gMapPolys;
    n = 0;
    while (e->type != 0) {
        if (gCameraX >= e->x0 && e->x1 >= gCameraX && gCameraY >= e->y0 && e->y1 >= gCameraY) {
            if (n + e->size > 0x1000) {
                return;
            }
            p = &gMapPolyPackets[gDrawBufferIndex][n];
            ot = e->ot;
            mode = e->mode;
            switch (e->type) {
            case 1:
                a = e->v[0];
                ((BgSprt *)p)->dm = e->p.s.dm;
                ((BgSprt *)p)->sp = e->p.s.sp;
                ((BgSprt *)p)->sp.x0 = ((BgSprt *)p)->sp.x0 - gCameraXByDepth[a] + 0xA0;
                ((BgSprt *)p)->sp.y0 = ((BgSprt *)p)->sp.y0 - gCameraYByDepth[a] + 0x70;
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot + 4], &((BgSprt *)p)->sp);
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot + 4], &((BgSprt *)p)->dm);
                break;
            case 2:
                a = e->v[0];
                b = e->v[1];
                c = e->v[2];
                k = mode & 0xF;
                if (k != 0) {
                    switch (k) {
                    default:
                        i = 0;
                        break;
                    case 4:
                        i = e->p.f3.y0 - gCameraYByDepth[a];
                        break;
                    case 5:
                        i = (gCameraXByDepth[a] - e->p.f3.x0) + (e->p.f3.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    case 6:
                        i = -((e->p.f3.x0 - gCameraXByDepth[a]) * 2) + (e->p.f3.y0 - gCameraYByDepth[a]);
                        break;
                    case 7:
                        i = gCameraXByDepth[a] - e->p.f3.x0;
                        break;
                    case 8:
                        i = -((e->p.f3.x0 - gCameraXByDepth[a]) * 2) - (e->p.f3.y0 - gCameraYByDepth[a]);
                        break;
                    case 9:
                        i = (gCameraXByDepth[a] - e->p.f3.x0) - (e->p.f3.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    case 10:
                        i = gCameraYByDepth[a] - e->p.f3.y0;
                        break;
                    case 11:
                        i = (e->p.f3.x0 - gCameraXByDepth[a]) - (e->p.f3.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    case 12:
                        i = (e->p.f3.x0 - gCameraXByDepth[a]) * 2 - (e->p.f3.y0 - gCameraYByDepth[a]);
                        break;
                    case 13:
                        i = e->p.f3.x0 - gCameraXByDepth[a];
                        break;
                    case 14:
                        i = (e->p.f3.x0 - gCameraXByDepth[a]) * 2 + (e->p.f3.y0 - gCameraYByDepth[a]);
                        break;
                    case 15:
                        i = (e->p.f3.x0 - gCameraXByDepth[a]) + (e->p.f3.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    }
                    if (i < 0) {
                        break;
                    }
                }
                *(PolyFT3 *)p = e->p.f3;
                ((PolyFT3 *)p)->x0 = ((PolyFT3 *)p)->x0 - gCameraXByDepth[a] + 0xA0;
                ((PolyFT3 *)p)->y0 = ((PolyFT3 *)p)->y0 - gCameraYByDepth[a] + 0x70;
                ((PolyFT3 *)p)->x1 = ((PolyFT3 *)p)->x1 - gCameraXByDepth[b] + 0xA0;
                ((PolyFT3 *)p)->y1 = ((PolyFT3 *)p)->y1 - gCameraYByDepth[b] + 0x70;
                ((PolyFT3 *)p)->x2 = ((PolyFT3 *)p)->x2 - gCameraXByDepth[c] + 0xA0;
                ((PolyFT3 *)p)->y2 = ((PolyFT3 *)p)->y2 - gCameraYByDepth[c] + 0x70;
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot + 4], p);
                break;
            case 3:
                a = e->v[0];
                b = e->v[1];
                c = e->v[2];
                w = e->v[3];
                k = mode & 0xF;
                if (k != 0) {
                    switch (k) {
                    default:
                        i = 0;
                        break;
                    case 4:
                        i = e->p.f4.y0 - gCameraYByDepth[a];
                        break;
                    case 5:
                        i = (gCameraXByDepth[a] - e->p.f4.x0) + (e->p.f4.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    case 6:
                        i = -((e->p.f4.x0 - gCameraXByDepth[a]) * 2) + (e->p.f4.y0 - gCameraYByDepth[a]);
                        break;
                    case 7:
                        i = gCameraXByDepth[a] - e->p.f4.x0;
                        break;
                    case 8:
                        i = -((e->p.f4.x0 - gCameraXByDepth[a]) * 2) - (e->p.f4.y0 - gCameraYByDepth[a]);
                        break;
                    case 9:
                        i = (gCameraXByDepth[a] - e->p.f4.x0) - (e->p.f4.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    case 10:
                        i = gCameraYByDepth[a] - e->p.f4.y0;
                        break;
                    case 11:
                        i = (e->p.f4.x0 - gCameraXByDepth[a]) - (e->p.f4.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    case 12:
                        i = (e->p.f4.x0 - gCameraXByDepth[a]) * 2 - (e->p.f4.y0 - gCameraYByDepth[a]);
                        break;
                    case 13:
                        i = e->p.f4.x0 - gCameraXByDepth[a];
                        break;
                    case 14:
                        i = (e->p.f4.x0 - gCameraXByDepth[a]) * 2 + (e->p.f4.y0 - gCameraYByDepth[a]);
                        break;
                    case 15:
                        i = (e->p.f4.x0 - gCameraXByDepth[a]) + (e->p.f4.y0 - gCameraYByDepth[a]) * 2;
                        break;
                    }
                    if (i < 0) {
                        break;
                    }
                }
                *(PolyFT4 *)p = e->p.f4;
                ((PolyFT4 *)p)->x0 = ((PolyFT4 *)p)->x0 - gCameraXByDepth[a] + 0xA0;
                ((PolyFT4 *)p)->y0 = ((PolyFT4 *)p)->y0 - gCameraYByDepth[a] + 0x70;
                ((PolyFT4 *)p)->x1 = ((PolyFT4 *)p)->x1 - gCameraXByDepth[b] + 0xA0;
                ((PolyFT4 *)p)->y1 = ((PolyFT4 *)p)->y1 - gCameraYByDepth[b] + 0x70;
                ((PolyFT4 *)p)->x2 = ((PolyFT4 *)p)->x2 - gCameraXByDepth[w] + 0xA0;
                ((PolyFT4 *)p)->y2 = ((PolyFT4 *)p)->y2 - gCameraYByDepth[w] + 0x70;
                ((PolyFT4 *)p)->x3 = ((PolyFT4 *)p)->x3 - gCameraXByDepth[c] + 0xA0;
                ((PolyFT4 *)p)->y3 = ((PolyFT4 *)p)->y3 - gCameraYByDepth[c] + 0x70;
                AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot + 4], p);
                break;
            }
            n += e->size;
        }
        e = (BgEnt *)((u8 *)e + (e->size * 2 + 0x14));
    }
}

void BackgroundDraw(void)
{
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gBackgroundLeftSprites[gDrawBufferIndex]);
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gBackgroundLeftModes[gDrawBufferIndex]);
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gBackgroundRightSprites[gDrawBufferIndex]);
    AddPrim(&gOrderingTables[gDrawBufferIndex], &gBackgroundRightModes[gDrawBufferIndex]);
}

void MapDrawAll(void)
{
    void *p;

    p = MapBuildFrontTiles(gCameraX, gCameraY, gMapFrontCells, &gFrontTilePackets[gDrawBufferIndex]);
    AddPrims(&gOrderingTables[gDrawBufferIndex].ot[36], p, &gFrontTilePackets[gDrawBufferIndex]);
    p = MapBuildBackTiles((gCameraX + 0xA0) * 14 / 16 - 0x84, (gCameraY + 0x70) * 14 / 16 - 0x62, gMapBackCells, &gBackTilePackets[gDrawBufferIndex]);
    AddPrims(&gOrderingTables[gDrawBufferIndex].ot[28], p, &gBackTilePackets[gDrawBufferIndex]);
    MapDrawPolys();
}

/* Matches with a maspsx fix: ASPSX treats the mflo ending its div macro
 * like a load (nop if the next insn reads it, nop after a label if the
 * delay crosses one). Only the two nops after mflo differ now. */
void CameraSaveRatio(void)
{
    short d;
    int t;

    t = gMapFrontWidth;
    d = t * 16 - 0x140;
    if (d) {
        gCameraRatioX = (gCameraX << 12) / d;
    } else {
        gCameraRatioX = 0x800;
    }
    t = gMapFrontHeight;
    d = t * 16 - 0xE0;
    if (d) {
        gCameraRatioY = (gCameraY << 12) / d;
    } else {
        gCameraRatioY = 0x800;
    }
}
