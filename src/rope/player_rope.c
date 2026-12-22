#include "common.h"
#include "psyq/libgpu.h"
#include "game/collision.h"
#include "game/main.h"
#include "game/map.h"
#include "game/object.h"
#include "game/player.h"
#include "game/sound.h"
#include "game/stage.h"
#include "game/util.h"

/* GPU primitives (PsyQ DR_MODE / SPRT layout) */

/* sprite cell: offset, texture coordinates and size */

/* Player object (gPlayer) */

/* generic object (0x34 bytes), gObjects[] */

/* Obj type info: max hook offsets at 0x34/0x36 */

/* rope node, o + 0xA6 + 0x10 * k */

short gMapPixelWidth;
short gMapPixelHeight;

short gDoorAngle;
short gDoorPixelX;
short gDoorPixelY;
short gDrawBufferIndex;

int MathAtan2();

void PlayerPlaceAtStart(x, y, dir)
short x, y, dir;
{
    int r;

    gPlayer.x = x << 8;
    gPlayer.y = (y << 8) - 0x800;
    gPlayer.vy = 0x600;
    gPlayer.flags = (gPlayer.flags & 0xFFFE) | (dir != 0);
    r = CollideMove16x32(&gPlayer);
    if (r & 0x8000) {
        gPlayer.flags |= 2;
    }
    gPlayer.floorAttr = (r >> 16) & 0xFF;
    gPlayer.vx = gTileAttrBeltSpeed[gPlayer.floorAttr];
    gPlayer.vy = 0;
    gPlayer.pixelX = (gPlayer.x >> 8) - (gPlayer.flags & 1);
    gPlayer.pixelY = gPlayer.y >> 8;
}

void PlayerStartDeath(Player *o, short type) {
    if ((o->flags & 0x8000) && !o->doorTimer && !o->deathTimer) {
        o->deathTimer = 0x3C;
        o->stunTimer = 0;
        o->ropeState |= 0x80;
        gStageFlags |= 0x400;
        switch (type) {
        case 3:
            SoundPlaySe(0xB);
            o->deathMode = 1;
            o->deathAnimTimer = 0x80;
            o->crushHeight = 0x20;
            o->deathAnimStep = 0;
            o->bodyFrame = 0xF5;
            break;
        case 0:
        case 1:
        case 4:
            SoundPlaySe(8);
            o->deathAnimTimer = 0x80;
            o->deathMode = 0;
            o->deathAnimStep = 0;
            o->bodyFrame = 0xEF;
            break;
        case 2:
            o->deathAnimTimer = 2;
            o->deathMode = 0;
            o->bodyFrame = 0xEF;
            break;
        }
    }
}

void DoorStartOpening(short x, short y) {
    MapCell *p;
    int i;

    x -= 0x18;
    y -= 0x20;
    gDoorPixelX = x;
    gDoorAngle = 0;
    gDoorPixelY = y;
    i = ((y >> 4) + 1) * gMapBackWidth + 2;
    p = &gMapBackCells[(x >> 4) + i];
    MAP_CELL_V(&p[0]) += 0x2A;
    MAP_CELL_V(&p[1]) += 0x2A;
    MAP_CELL_V(&p[2]) += 0x2A;
    p += gMapBackWidth;
    MAP_CELL_V(&p[0]) += 0x2A;
    MAP_CELL_V(&p[1]) += 0x2A;
    MAP_CELL_V(&p[2]) += 0x2A;
    p += gMapBackWidth;
    MAP_CELL_V(&p[0]) += 0x2A;
    MAP_CELL_V(&p[1]) += 0x2A;
    MAP_CELL_V(&p[2]) += 0x2A;
}

void PlayerUpdateMain(void) {
    PlayerUpdate(&gPlayer);
}

void PlayerMaskHeldPad(void) {
    gPlayerPadHeld[0] = -1;
}

void RopeInit(Player *o) {
    short i;

    o->ropeState = 0;
    o->unk6E = 0;
    o->castInput = 0;
    o->castStepX = 0;
    o->castStepY = 0;
    o->castTimer = 0;
    o->ropeRestLength = 0;
    o->ropeLength = 0;
    o->reelInput = 0;
    o->reelHoldTime = 0;
    o->hookTarget = 0;
    o->catchProgress = 0;
    o->aimIndex = 0;
    o->reelFrames = 0;
    o->armY = 0;
    o->armX = 0;
    o->overstretch = 0;
    o->lostLureAngle = 0;
    for (i = 0; i < 32; i++) {
        gLureEyeOffsets[i].x = kSinTable[((i << 5) + 0x100) & 0x3FF] * 14 / 1024;
        gLureEyeOffsets[i].y = kSinTable[(i << 5) & 0x3FF] * 14 / 1024;
    }
}

void RopeDetachLure(Player *o) {
    short a;

    a = MathAtan2(o->ropeNodes[1].x - o->ropeNodes[2].x, o->ropeNodes[1].y - o->ropeNodes[2].y);
    o->lostLureVx = (kSinTable[a & 0x3FF] + 8) >> 4;
    o->lostLureVy = (kSinTable[(a - 0x100) & 0x3FF] + 8) >> 4;
    o->lostLureX = o->ropeNodes[0].x << 4;
    o->lostLureY = o->ropeNodes[0].y << 4;
    o->lostLureAngle = (u_char)o->ropeNodes[0].flags | 0x8000;
    o->lostLureSpin = (o->lostLureVx < 0) ? 0x30 : -0x30;
}

#define RN ((RopeNode *)&o->ropeNodes[0].x)

static inline int RopeCheckBreakInline(Player *o) {
    if (o->ropeState & 0x200) {
        o->ropeState = (o->ropeState & ~0x200) | 0x800;
        SoundPlaySe(7);
        RopeDetachLure(o);
        return 1;
    }
    return 0;
}

static inline void RopeReleaseInline(Player *o) {
    Object *e;

    if (o->hookTarget && (o->hookTarget & 0xF000) == 0x1000) {
        e = &gObjects[o->hookTarget & 0xFF];
        if (e->hookState && e->hookState != -0x10) {
            ObjectPlayStunSound(e);
        }
        e->hookState = 0x78;
        e->flags &= 0xE0FF;
    }
    o->ropeState &= 0x9FFF;
}

static inline void RopeSolveAndReleaseInline(Player *o) {
    if (RopeUpdate(o, 0)) {
        DebugPrintf(kRopeErrorText);
    }
    o->ropeRestLength = o->ropeLength;
    RopeCheckBreak(o);
    RopeReleaseInline(o);
}

/* Runs the rope for one frame: cast, flight, sticking to a tile or an object, reeling in.
 *
 * Every instruction matches. Five details have no run-time effect and were inferred from the
 * generated code, so the original text may have differed there:
 *  - `unk76 = 1` is stored twice. The target's store order needs one more store of a value that the
 *    field already holds; which field was repeated is not known.
 *  - `total` starts at 0 although it is always set before use, and it is a copy of `len`.
 *  - `m` is the length still to be reeled in; the same variable then holds p[1].y at the end.
 *  - The leftover length passes through a short before it goes back into `m`.
 *  - p[1].y is read unsigned there; `y` keeps only the low 16 bits, so the sign does not matter.
 */
void PlayerUpdateRope(Player *o) {
    RopeNode *p;
    Object *e;
    short d, i, old, n;
    short x, y, bi;
    u16 best;
    short vx, vy;
    u16 ddx, ddy;
    u16 v;
    short removed;
    short t;
    int ang;
    int len;
    int total = 0;
    int m;

    if (o->lostLureAngle & 0x8000) {
        o->lostLureVy += 5;
        if (o->lostLureVy >= 0x60) {
            o->lostLureVy = 0x60;
        }
        o->lostLureX += o->lostLureVx;
        o->lostLureY += o->lostLureVy;
        if (o->lostLureSpin) {
            if (o->lostLureSpin >= 0) {
                o->lostLureSpin--;
            } else {
                o->lostLureSpin++;
            }
            o->lostLureAngle = ((o->lostLureAngle + o->lostLureSpin) & 0xFF) | 0x8000;
        }
        if ((o->lostLureY >> 8) > gMapPixelHeight + 0x20) {
            o->lostLureAngle = 0;
        }
    }
    if (o->inputPressed & 0xF20) {
        o->ropeState |= 0x1000;
        o->castInput = o->inputHeld;
    }
    if (!(o->inputHeld & 0xF20)) {
        o->ropeState &= 0xEFFF;
    }
    if (!(o->ropeState & 0x8000)) {
        if (o->castTimer) {
            if (o->castTimer >= 0x1D) {
                o->castTimer = 0;
            } else {
                if (o->castTimer >= 5) {
                    o->castTimer = 4;
                }
                o->castTimer--;
            }
        }
        if ((o->ropeState & 0x1000) && (o->flags & 0xB000) == 0x8000 && o->catchProgress == 0 && o->doorTimer == 0 &&
            o->deathTimer == 0 && o->stunTimer < 0x50 && o->stunKind == 0) {
            n = ((u16)o->castInput >> 8) & 0xF;
            if (n == 0) {
                n = o->castInput & 0xF;
            }
            n = kPadToDirection[n];
            if (n == -1) {
                n = (o->flags & 1) << 2;
            }
            o->ropeState = n | 0xA000;
            o->unk6E = 0;
            o->ropeNodes[0].x = o->ropeNodes[0].contactX = o->ropeNodes[0].prevX = o->ropeNodes[1].x = o->ropeNodes[1].contactX = o->ropeNodes[1].prevX = o->pixelX;
            o->ropeNodes[0].y = o->ropeNodes[0].contactY = o->ropeNodes[0].prevY = o->ropeNodes[1].y = o->ropeNodes[1].contactY = o->ropeNodes[1].prevY = o->pixelY;
            RN[0].flags = kCastStartAngle[n];
            RN[0].tileAttr = 0;
            o->castStepY = o->castStepX = 0x80;
            o->ropeNodeCount = o->castTimer = 1;
            o->ropeLength = 0;
            o->ropeRestLength = 0;
            o->reelInput = 0;
            o->reelHoldTime = 0;
            o->hookTarget = 0;
            o->hookPullScale = 0;
            o->aimIndex = 0;
            o->reelFrames = 0;
            o->overstretch = 0;
            o->castTimer = 1;
            o->lostLureAngle = 0;
            SoundPlaySe(4);
            if (RopeUpdate(o, 0)) {
                DebugPrintf(kRopeErrorText);
            }
            o->ropeRestLength = o->ropeLength;
            RopeCheckBreakInline(o);
        }
        return;
    }
    if (o->castTimer < 0x20) {
        o->castTimer++;
    }
    if (o->ropeState & 0x4000) {
        if (!(o->inputHeld & 0xF20) || (o->ropeState & 0x80)) {
            RopeSolveAndReleaseInline(o);
            return;
        }
        if (o->hookTarget && (o->hookTarget & 0xF000) == 0x1000) {
            e = &gObjects[o->hookTarget & 0xFF];
            o->ropeNodes[0].x = e->pixelX + o->hookOffsetX;
            o->ropeNodes[0].y = e->pixelY + o->hookOffsetY;
        }
        d = (o->inputHeld & 0xF) | ((o->flags & 2) << 3);
        old = o->ropeRestLength;
        if (d == o->reelInput) {
            if (o->reelHoldTime < 4) {
                o->reelHoldTime++;
                n = 0;
            } else {
                n = d & 0xF;
                if (o->reelHoldTime < 8) {
                    o->reelHoldTime++;
                }
            }
        } else {
            o->reelInput = d;
            o->reelHoldTime = 0;
            n = 0;
        }
        if (n == 1) {
            o->ropeRestLength += (o->reelHoldTime < 6) ? 1 : 2;
            if (o->ropeRestLength >= 0x70) {
                o->ropeRestLength = 0x70;
            }
        }
        if (n == 4) {
            i = o->ropeRestLength;
            o->ropeRestLength -= (o->reelHoldTime < 6) ? 1 : 2;
            if (o->ropeRestLength < 0 && (o->hookTarget & 0xF000) != 0x1000) {
                o->ropeRestLength = 0;
            }
            if (o->ropeRestLength - o->ropeLength < -8) {
                if (o->ropeRestLength - o->ropeLength < -0x18) {
                    o->ropeRestLength = i;
                } else if (o->flags & 2) {
                    o->ropeRestLength++;
                }
            }
        }
        if (old == o->ropeRestLength) {
            o->reelFrames = 0;
        } else {
            o->reelFrames++;
        }
        if (RopeUpdate(o, 0)) {
            DebugPrintf(kRopeErrorText);
        }
        if (RopeCheckBreakInline(o)) {
            RopeReleaseInline(o);
            return;
        }
        t = o->ropeLength - o->ropeRestLength - 0x3C;
        if (t >= 0) {
            o->overstretch += t;
            if (o->overstretch >= 0x40) {
                o->ropeState = (o->ropeState & 0x9FFF) | 0x800;
                SoundPlaySe(7);
                RopeDetachLure(o);
                RopeReleaseInline(o);
                return;
            }
        } else {
            o->overstretch = 0;
        }
        if (gTileAttrFlags[RN[0].tileAttr] & 2) {
            RopeReleaseInline(o);
        }
        return;
    }
    if (o->ropeState & 0x2000) {
        for (i = 8; i != 0; i--) {
            n = MapTestPoint(o->ropeNodes[0].x, o->ropeNodes[0].y);
            if (n == 0) {
                break;
            }
            o->ropeNodes[0].y += ((unsigned short)gTileAttrMoveY[n & 0xFF]);
            if (i == 1) {
                DebugPrintf(kRopeErrorText);
            }
        }
        d = o->ropeState & 7;
        if (o->ropeState & 1) {
            vx = 0xC8;
            vy = 0xA0;
        } else {
            vx = vy = 0x100;
        }
        x = o->ropeNodes[0].x;
        y = o->ropeNodes[0].y;
        ddx = kDirectionX[d];
        ddy = kDirectionY[d];
        for (i = 4; i != 0; i--) {
            o->castStepX -= vx;
            if (o->castStepX < 0) {
                o->castStepX += 0x100;
                x += ddx;
            }
            o->castStepY -= vy;
            if (o->castStepY < 0) {
                o->castStepY += 0x100;
                y += ddy;
            }
            if ((u16)x >= ((unsigned short)gMapPixelWidth)) {
                RopeSolveAndReleaseInline(o);
                return;
            }
            n = MapTestPoint(x, y);
            if (n) {
                if (y < -0xC || y >= gMapPixelHeight + 0xC || (gTileAttrFlags[n & 0xFF] & 2)) {
                    SoundPlaySe(5);
                    RopeSolveAndReleaseInline(o);
                    return;
                }
                o->hookTarget = 0;
                o->ropeState = (o->ropeState & 0x9FFF) | 0x4000;
                if (x != o->ropeNodes[0].x) {
                    d = (x - o->ropeNodes[0].x >= 0) ? 2 : 0;
                } else {
                    d = 1;
                }
                if (y != o->ropeNodes[0].y) {
                    d |= (y - o->ropeNodes[0].y >= 0) ? 8 : 0;
                } else {
                    d |= 4;
                }
                d = kStepToDirection[d];
                o->ropeState = (o->ropeState & 0xFFF8) | d;
                RN[0].contactX = o->ropeNodes[0].x + kDirectionX[d];
                RN[0].contactY = o->ropeNodes[0].y + kDirectionY[d];
                if (RopeUpdate(o, 0)) {
                    DebugPrintf(kRopeErrorText);
                }
                o->ropeRestLength = o->ropeLength;
                if (RopeCheckBreakInline(o)) {
                    RopeReleaseInline(o);
                    return;
                }
                RN[0].tileAttr = MapTestPoint(RN[0].contactX, RN[0].contactY);
                SoundPlaySe(5);
                return;
            }
            o->ropeNodes[0].x = x;
            o->ropeNodes[0].y = y;
        }
        best = 0xFFFF;
        for (n = bi = 0; n < 16; n++) {
            if ((gObjects[n].flags & 0x9000) == 0x8000) {
                e = &gObjects[n];
                x = e->pixelX - o->ropeNodes[0].x;
                if (x < 0) {
                    x = -x;
                }
                y = e->pixelY + e->boxOffsetY - o->ropeNodes[0].y;
                if (y < 0) {
                    y = -y;
                }
                if (x + y < 0x100) {
                    v = e->hookState + ((x + y) << 4);
                    if (best > v) {
                        best = v;
                        bi = n;
                    }
                }
            }
        }
        if ((u16)best != 0xFFFF) {
            e = &gObjects[bi];
            if ((u16)(e->halfWidth + (e->pixelX - o->ropeNodes[0].x)) <= e->halfWidth * 2 &&
                (u16)(e->halfHeight + (e->pixelY + e->boxOffsetY - o->ropeNodes[0].y)) <= e->halfHeight * 2) {
                o->hookTarget = bi | 0x1000;
                if (e->hookState >= 0) {
                    e->hookState = -1;
                }
                o->catchProgress = 0;
                t = o->ropeNodes[0].x - e->pixelX;
                o->hookOffsetX = t;
                n = t;
                if (t < 0) {
                    n = -t;
                }
                if (e->def->hookMaxX < n) {
                    v = e->def->hookMaxX;
                    if (t < 0) {
                        v = -v;
                    }
                    o->hookOffsetX = v;
                }
                t = o->ropeNodes[0].y - e->pixelY;
                o->hookOffsetY = t;
                n = t;
                if (t < 0) {
                    n = -t;
                }
                if (e->def->hookMaxY < n) {
                    v = e->def->hookMaxY;
                    if (t < 0) {
                        v = -v;
                    }
                    o->hookOffsetY = v;
                }
                RN[0].tileAttr = 0;
                o->ropeState = (o->ropeState & 0x9FFF) | 0x4000;
                if (RopeUpdate(o, 0)) {
                    DebugPrintf(kRopeErrorText);
                }
                o->ropeRestLength = o->ropeLength;
                SoundPlaySe(6);
                return;
            }
        }
        if (RopeUpdate(o, 0)) {
            DebugPrintf(kRopeErrorText);
        }
        o->ropeRestLength = o->ropeLength;
        if ((o->inputHeld & 0xF20) && !(o->ropeState & 0x80) && o->ropeLength < 0x68) {
            return;
        }
        RopeReleaseInline(o);
        return;
    }
    o->ropeLength -= 8;
    if (o->ropeLength < 0) {
    gone:
        o->hookTarget = 0;
        o->ropeState &= 0x1000;
        return;
    }
    m = -8;
    removed = 0;
    for (;;) {
        len = RN[1].length;
        if (len + (short)m < 0) {
            if (--o->ropeNodeCount == 0) {
                goto gone;
            }
            m += len;
            p = &RN[1];
            for (i = 0; i <= o->ropeNodeCount; i++) {
                p[i] = p[i + 1];
            }
            removed = 1;
            continue;
        }
        d = len + m;
        RN[1].length = d;
        if ((o->inputHeld & 0xF20) && !(o->ropeState & 0x1900) && !(o->flags & 0x2000) && !(*(gTileAttrFlags + RN[1].tileAttr) & 2)) {
            if ((u8)d < 2) {
                m = (short)~(u8)d;
                continue;
            }
            if (removed) {
                o->hookTarget = 0;
                p = RN;
                p[0].x = p[1].x;
                p[0].y = p[1].y;
                ang = MathAtan2(p[2].x - p[1].x, p[2].y - p[1].y);
                p[0].flags = (p[0].flags & 0x7800) | (((ang - 0xF8) >> 2) & 0xFC);
                p[0].tileAttr = p[1].tileAttr;
                if (p[1].contactX != p[1].x) {
                    d = (p[1].contactX < p[1].x) << 2;
                } else {
                    d = 6;
                    if (p[1].contactY >= p[1].y) {
                        d = 2;
                    }
                }
                o->ropeState = (o->ropeState & 0xFFF8) | d;
                p[0].contactX = o->ropeNodes[0].x + kDirectionX[d];
                p[0].contactY = o->ropeNodes[0].y + kDirectionY[d];
                p[1].flags &= 0x7FFF;
                if (RopeUpdate(o, 0xFFFF)) {
                    DebugPrintf(kRopeErrorText);
                }
                if (RopeCheckBreakInline(o)) {
                    RopeReleaseInline(o);
                    return;
                }
                o->ropeState = (o->ropeState & 0x9FFF) | 0x4000;
                o->ropeRestLength = o->ropeLength;
                SoundPlaySe(5);
                return;
            }
        }
        break;
    }
    p = RN;
    x = p[1].x - p[2].x;
    total = len;
    len = x * p[1].length / total;
    p[1].x = p[2].x + len;
    m = (u16)p[1].y;
    y = m - p[2].y;
    p[1].y = p[2].y + y * p[1].length / total;
    p[1].flags = (p[1].flags & 0x7FFF) | 0x4000;
    ang = MathAtan2(x, y);
    if (RopeUpdate(o, (ang + 0x100) & 0x3FF)) {
        DebugPrintf(kRopeErrorText);
    }
    o->ropeState = (o->ropeState & 0xFFF8) | (((RN[0].flags + 0x90) & 0xE0) >> 5);
}
#undef RN

/* PsyQ libgpu.h style primitive setters */
#define setXY0(p, _x0, _y0) ((p)->x0 = (_x0), (p)->y0 = (_y0))
#define setWH(p, _w, _h) ((p)->w = (_w), (p)->h = (_h))
#define setUV0(p, _u0, _v0) ((p)->u0 = (_u0), (p)->v0 = (_v0))

void LureDraw(Player *o, short x, short y, short a, short b, short ot) {
    LureCell *t;
    short u, v, w, h, sx, sy;
    short i;

    if (x < -0x1F || x >= (short)((unsigned short)gMapPixelWidth) + 0x20 || y < -0x1F || y >= gMapPixelHeight + 0x20) {
        return;
    }
    t = &kLureHookCells[b & 7];
    u = t->u;
    v = t->v;
    w = t->w;
    h = t->h;
    sx = x + ((u16)t->x);
    sy = y + ((u16)t->y);
    i = ((a + 1) >> 1) & 0x1F;
    setXY0(&o->lureHookSprites[gDrawBufferIndex], sx, sy);
    setWH(&o->lureHookSprites[gDrawBufferIndex], w, h);
    setUV0(&o->lureHookSprites[gDrawBufferIndex], u - 0x80, v + 0x30);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot], &o->lureHookSprites[gDrawBufferIndex]);
    t = &kLureBodyCells[i];
    u = t->u;
    v = t->v;
    w = t->w;
    h = t->h;
    sx = x + ((u16)t->x);
    sy = y + ((u16)t->y);
    setXY0(&o->lureBodySprites[gDrawBufferIndex], sx, sy);
    setWH(&o->lureBodySprites[gDrawBufferIndex], w, h);
    setUV0(&o->lureBodySprites[gDrawBufferIndex], u - 0x80, v + 0x30);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot], &o->lureBodySprites[gDrawBufferIndex]);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[ot], &o->lureDrawModes[gDrawBufferIndex]);
}

/* RopeDraw: draws the rope as a chain of line segments. The line pointer is
   stepped by `p++` in the AddPrim call, so loop.c walks a second copy of it. */

#define PRJX(v) (((v) - gCameraXByDepth[0x20]) * 60 / 64 + 0xA0)
#define PRJY(v) (((v) - gCameraYByDepth[0x20]) * 60 / 64 + 0x70)

void RopeDraw(Player *o) {
    LINE_F2 *p;
    RopeNode *n;
    short cnt, acc;
    short *pn;
    short i, d98, d9A;
    short x, y, nx, ny, s, e, len, ex, ey, pos, next;
    short sx, sy;
    u16 f;

    f = o->ropeState;
    if (o->ropeState & 0x8000) {
        if (f & 0x800) {
            if (o->lostLureAngle & 0x8000) {
                sx = PRJX(o->lostLureX >> 4);
                sy = PRJY(o->lostLureY >> 4);
                LureDraw(o, sx, sy, (o->lostLureAngle + 2) >> 2, (o->lostLureAngle - o->lostLureSpin * 2) >> 5, 0x25);
            }
        } else {
            sx = PRJX(o->ropeNodes[0].x);
            sy = PRJY(o->ropeNodes[0].y);
            LureDraw(o, sx, sy, (((RopeNode *)&o->ropeNodes[0].x)->flags + 2) >> 2, f & 7, 0x21);
        }
        cnt = 0x18;
        p = o->ropeLines[gDrawBufferIndex];
        pn = &o->ropeNodes[1].x;
        acc = 0;
        d98 = o->ropeLength - 12;
        if (d98 <= 0) {
            d98 = 1;
        }
        d9A = o->ropeRestLength;
        if (d9A <= 0) {
            d9A = 1;
        }
        i = 1;
        n = (RopeNode *)&o->ropeNodes[0].x;
        x = o->ropeNodes[0].x + gLureEyeOffsets[((n->flags + 4) >> 3) & 0x1F].x;
        y = o->ropeNodes[0].y + gLureEyeOffsets[((n->flags + 4) >> 3) & 0x1F].y;
        for (; i <= o->ropeNodeCount; i++) {
            n = (RopeNode *)pn;
            if ((n->flags & 0x80C0) != 0x80C0) {
                s = d9A * acc / d98;
                e = d9A * (acc + n->length) / d98;
                len = e - s;
                if (len <= 0) {
                    len = 1;
                }
                if (i != o->ropeNodeCount) {
                    ex = n[1].x - x;
                    ey = n[1].y - y;
                } else {
                    if (o->flags & 1) {
                        ex = o->armX + kRodTipOffset[o->aimIndex].x - x;
                    } else {
                        ex = o->armX - kRodTipOffset[o->aimIndex].x - x;
                    }
                    ey = o->armY + kRodTipOffset[o->aimIndex].y - y;
                }
                nx = x;
                ny = y;
                pos = s;
                while (1) {
                    short ax, ay;

                    next = (pos | 0xF) + 1;
                    if (next > e) {
                        next = e;
                    }
                    ax = x + ex * (next - s) / len;
                    ay = y + ey * (next - s) / len;
                    p->x0 = PRJX(nx);
                    p->y0 = PRJY(ny);
                    p->x1 = PRJX(ax);
                    p->y1 = PRJY(ay);
                    if (pos & 0x10) {
                        p->r0 = 0xFF;
                        p->g0 = 0xE6;
                        p->b0 = 0xF0;
                    } else {
                        p->r0 = 0xF0;
                        p->g0 = 0x64;
                        p->b0 = 0x64;
                    }
                    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0x21], p++);
                    if (--cnt <= 0 || next == e) {
                        break;
                    }
                    nx = ax;
                    ny = ay;
                    pos = next;
                }
            }
            if (cnt <= 0) {
                break;
            }
            acc += n->length;
            pn += 8;
            x = pn[0];
            y = pn[1];
        }
    } else {
        if (o->lostLureAngle & 0x8000) {
            sx = PRJX(o->lostLureX >> 4);
            sy = PRJY(o->lostLureY >> 4);
            LureDraw(o, sx, sy, (o->lostLureAngle + 2) >> 2, (o->lostLureAngle - o->lostLureSpin * 2) >> 5, 0x25);
        }
    }
}

int RopeCheckBreak(Player *o) {
    if (o->ropeState & 0x200) {
        o->ropeState = (o->ropeState & ~0x200) | 0x800;
        SoundPlaySe(7);
        RopeDetachLure(o);
        return 1;
    }
    return 0;
}

void RopeRelease(Player *o) {
    Object *e;

    if (o->hookTarget && (o->hookTarget & 0xF000) == 0x1000) {
        e = &gObjects[o->hookTarget & 0xFF];
        if (e->hookState && e->hookState != -0x10) {
            ObjectPlayStunSound(e);
        }
        e->hookState = 0x78;
        e->flags &= 0xE0FF;
    }
    o->ropeState &= 0x9FFF;
}

/* ":\n:ERROR!!\n:\n" -- shared with PlayerUpdateRope (still asm) */
INCLUDE_RODATA("asm/nonmatchings/rope/player_rope", kRopeErrorText);

void RopeSolveAndRelease(Player *o) {
    Object *e;

    if (RopeUpdate(o, 0)) {
        DebugPrintf(kRopeErrorText);
    }
    o->ropeRestLength = o->ropeLength;
    RopeCheckBreak(o);
    if (o->hookTarget && (o->hookTarget & 0xF000) == 0x1000) {
        e = &gObjects[o->hookTarget & 0xFF];
        if (e->hookState && e->hookState != -0x10) {
            ObjectPlayStunSound(e);
        }
        e->hookState = 0x78;
        e->flags &= 0xE0FF;
    }
    o->ropeState &= 0x9FFF;
}

void RopeDropLure(Player *o) {
    o->lostLureVx = (o->ropeNodes[0].x - o->ropeNodes[1].x >= 0) ? 0x18 : -0x18;
    o->lostLureVy = -0x40;
    o->lostLureX = o->ropeNodes[0].x << 4;
    o->lostLureY = o->ropeNodes[0].y << 4;
    o->lostLureAngle = (u_char)o->ropeNodes[0].flags | 0x8000;
    o->lostLureSpin = (o->lostLureVx < 0) ? 0x30 : -0x30;
}

void RopeInitMain(void) {
    RopeInit(&gPlayer);
}

void RopeUpdateMain(void) {
    PlayerUpdateRope(&gPlayer);
}

