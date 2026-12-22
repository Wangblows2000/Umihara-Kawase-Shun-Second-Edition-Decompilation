#include "common.h"
#include "game/collision.h"
#include "game/map.h"
#include "game/object.h"

u8 kPixelRowBits[8];
u8 *gMapShapes;
u8 *gMapAttrs;
short gMapPixelWidth;
short gMapPixelHeight;
short gMapWidth;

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
    row = ((unsigned short)gMapWidth) * ty + tx;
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
        row += ((unsigned short)gMapWidth);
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
int MapMoveBox4(Object *o)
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
    ox = o->x >> 8;
    oy = o->y >> 8;
    nx = o->x + o->vx;
    ny = o->y + o->vy;
    do {
        if ((nx >> 8) < 2) {
            nx = 0x200;
            fl |= 0x2000;
        }
        if ((nx >> 8) > (short)((unsigned short)gMapPixelWidth) - 2) {
            nx = ((short)((unsigned short)gMapPixelWidth) - 2) << 8;
            fl |= 0x1000;
        }
        tx = nx >> 8;
        ty = ny >> 8;
        r = MapTestBox4(tx, ty);
        if (r == 0) {
            o->x = nx;
            o->y = ny;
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
            o->x = nx;
            o->y = ((ny - (i << 8)) | 0xFF) + 0x100;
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
            o->x = nx;
            o->y = (ny + (j << 8)) & ~0xFF;
            return (fl & 0x3FFF) | 0x4000 | (last & ~0xFFFF);
        }
        if (o->vx >= 0) {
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

int ObjectMoveBox16x32(Object *o)
{
    int v;

    v = CollideMove16x32(o);
    o->floorAttr = (v >> 16) & 0xFF;
    o->flags = (((u16)o->flags) & 0xF0FF) | (v & 0xF00);
    return v;
}

int ObjectMoveBox12(Object *o)
{
    int v;

    v = CollideMove12x12(o);
    o->floorAttr = (v >> 16) & 0xFF;
    o->flags &= 0xF0FF;
    return v;
}

int ObjectMoveBox4(Object *o)
{
    int v;

    v = MapMoveBox4(o);
    o->floorAttr = (v >> 16) & 0xFF;
    o->flags &= 0xF0FF;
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

    if ((u16)x >= ((unsigned short)gMapPixelWidth)) {
        return -1;
    }
    if (y < 0) {
        y = -1;
    }
    if (gMapPixelHeight < y) {
        y = gMapPixelHeight;
    }
    idx = ((unsigned short)gMapWidth) * (y >> 3) + (x >> 3);
    c = gMapShapes[idx];
    bit = kTileColumnMasks[c][x & 7] & kPixelRowBits[y & 7];
    if (bit) {
        return (c << 8) | (short)(gMapAttrs[idx] | 0x8000);
    }
    return 0;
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

