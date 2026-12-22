#include "common.h"
#include "game/collision.h"
#include "game/gimmick.h"
#include "game/main.h"
#include "game/map.h"
#include "game/object.h"
#include "game/player.h"

extern short gDoorTiles[];

short gMapPixelWidth;
short gMapPixelHeight;
u8 *gMapShapes;
u8 *gMapAttrs;
u8 *gMapShapesBuffer;
u8 *gMapAttrsBuffer;
u8 *gMapShapesBelow;
u8 *gMapShapesAbove;
u8 *gMapAttrsBelow;
u8 *gMapAttrsAbove;
short gMapHeight;
short gMapWidth;

static inline void MapFillBorderColumn(u8 *p, short j, int s, u8 c) {
    p[j] = c;
    p[s + j] = c;
    p[j + s * 2] = c;
    p[j + s * 3] = c;
}

void MapLoadCollision(u8 *buf, short *hdr) {
    int i;
    short j;
    u8 *src1;
    u8 *src2;
    u8 *p;
    int w, h;
    u8 c;

    gMapWidth = hdr[1] * 2;
    gMapHeight = hdr[2] * 2;
    for (i = 0; i < 0x8000; i++) {
        buf[i] = 0;
    }
    if (gMapWidth * (gMapHeight + 8) * 2 > 0x7FFF) {
        FatalError();
    }
    gMapShapesAbove = buf + gMapWidth * 4 - gMapWidth;
    gMapAttrsBuffer = buf + gMapWidth * (gMapHeight + 8);
    gMapAttrsAbove = gMapAttrsBuffer + gMapWidth * 4 - gMapWidth;
    gMapShapesBuffer = buf;
    gMapShapes = buf + gMapWidth * 4;
    gMapAttrs = gMapAttrsBuffer + gMapWidth * 4;
    gMapShapesBelow = gMapShapes + gMapWidth * gMapHeight;
    gMapAttrsBelow = gMapAttrs + gMapWidth * gMapHeight;
    src1 = (u8 *)&hdr[hdr[0] + 1] + hdr[4] * 2;
    src2 = src1 + gMapWidth * gMapHeight;
    for (j = 0; j < gMapWidth * gMapHeight; j++) {
        gMapShapes[j] = *src1++;
        gMapAttrs[j] = *src2++;
    }
    w = gMapWidth;
    h = gMapHeight;
    gMapPixelWidth = w << 3;
    gMapPixelHeight = h << 3;
    gMapShapesAbove = gMapShapes - w;
    gMapAttrsAbove = gMapAttrs - w;
    gMapShapesBelow = gMapShapes + w * h;
    gMapAttrsBelow = gMapAttrs + w * h;
    for (j = 0; j < gMapWidth; j++) {
        MapFillBorderColumn(gMapShapesAbove, j, -gMapWidth, kTileShapeAbove[gMapShapes[j]]);
        MapFillBorderColumn(gMapShapesBelow, j, gMapWidth, kTileShapeBelow[gMapShapesBelow[j - gMapWidth]]);
        MapFillBorderColumn(gMapAttrsAbove, j, -gMapWidth, gMapAttrs[j]);
        MapFillBorderColumn(gMapAttrsBelow, j, gMapWidth, gMapAttrsBelow[j - gMapWidth]);
    }
}

void MapScanAttributes(void) {
    short i;
    short x, y;
    short idx, skip;
    short v;
    u8 a, b;

    for (i = 0; i < 4; i++) {
        gDoorTiles[i] = 0;
    }
    idx = 0;
    skip = 0;
    for (y = 0; y < gMapHeight; y++, idx++) {
        for (x = 0; x < gMapWidth - 1; idx++, x++) {
            if (skip == 0) {
                if (gMapShapes[idx]) {
                    a = 0;
                } else {
                    a = gMapAttrs[idx];
                }
                if (gMapShapes[idx + 1]) {
                    b = 0;
                } else {
                    b = gMapAttrs[idx + 1];
                }
                v = b | (a << 8);
                switch (v & 0xFF00) {
                case 0x200:
                    if (!(v & 0xFC)) {
                        gMapAttrs[idx + 1] = 0;
                        skip = 1;
                        gDoorTiles[v & 3] = x + y * gMapWidth;
                    }
                    if ((v & 0xFE) == 4) {
                        PlayerPlaceAtStart((x << 3) + 8, (y << 3) + 8, v == 0x204);
                        skip = 1;
                        gMapAttrs[idx] = gMapAttrs[idx + 1] = 0;
                    }
                    break;
                case 0x400:
                case 0x500:
                    ObjectSpawnFromMap((x << 3) + 8, (y << 3) + 8, (v & 0xFF00) == 0x400, v & 0xFF);
                    skip = 1;
                    gMapAttrs[idx] = gMapAttrs[idx + 1] = 0;
                    break;
                default:
                    if ((v & 0xFC00) == 0x1C00) {
                        PegRowAdd(x, y, (u8)(v >> 8));
                    } else if ((v & 0xF000) == 0x2000) {
                        LoopLiftAdd(x, y, (u8)(v >> 8));
                    } else if ((v & 0xF000) == 0x3000) {
                        PistonAdd(x, y, (u8)(v >> 8));
                    } else if ((v & 0xF800) == 0x4000 || (v & 0xF800) == 0x4800) {
                        LoadLiftAdd(x, y, (u8)(v >> 8));
                    }
                    break;
                }
            } else {
                skip--;
            }
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/map/map_load", kFootSlopeOffset);

INCLUDE_RODATA("asm/nonmatchings/map/map_load", kLeftFootSlopeBits);

INCLUDE_RODATA("asm/nonmatchings/map/map_load", kRightFootSlopeBits);

INCLUDE_RODATA("asm/nonmatchings/map/map_load", kCeilingSlopeAtLeft);

INCLUDE_RODATA("asm/nonmatchings/map/map_load", kCeilingSlopeAtRight);

INCLUDE_RODATA("asm/nonmatchings/map/map_load", kCeilingLeftSlopeFlag);

INCLUDE_RODATA("asm/nonmatchings/map/map_load", kCeilingRightSlopeFlag);

/* CollideMove16x32: player vs. map collision. What fixed the allocation:
   - The three probes (floor, ceiling, walls) sit in do{}while(0) macros that set bx/top, clamp top
     and, for floor and ceiling, scan 16 columns: the scan pseudos need one more loop-depth unit of
     refs (c0..c3/s/q before i, b, a), and sched does not move insns over the macro borders.
   - ABS_DIFF and LAND_ON_FLOOR are inferred. Each is used once; the evidence is only that the
     target's allocation needs a loop note around these statements (written out plainly, 32 and 47
     insns differ). The names, the contents and the exact borders of all these macros are inferred.
   - The "2 or 3 by direction" exit is written out at all five places (BUMP); jump2 merges the copies
     after allocation, but flow counted their refs of dir and res.
   - a and b hold first the column/base of a scan and then its extremum: with separate variables
     the allocation changes (56 insns differ).
   - r is computed first and d set inside the if; otherwise thread_jumps joins the two d tests.
   - flags is signed: ~0xC0 is then no andi constant until combine sees the 3-insn group, which gives
     the operand order (flags, m50). buf has 24 entries because the frame reserves 0x30 bytes. */

