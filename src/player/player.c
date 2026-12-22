#include "common.h"
#include "game/collision.h"
#include "game/input.h"
#include "game/map.h"
#include "game/object.h"
#include "game/player.h"
#include "game/sound.h"
#include "game/stage.h"
#include "game/util.h"

u16 gPlayerInputHeld;
short gDoorAngle;
/* NOTE: gStageFlags/gPadHeld are %gp_rel in StageLoop/GameOverRun but
 * absolute in PlayerUpdateDoor.. => this TU is probably two source files
 * (split somewhere between StageDrawFrozenFrame and PlayerUpdateDoor). */

/* PsyQ libgpu primitives */

/* Player object (instance: gPlayer) */

short gMapPixelHeight;

/* sprite sheet entry (after an 8-byte header); rect.x/y are signed draw offsets */

/* VSync callback: flip display/draw buffers, kick OT, sample pad */

void PlayerUpdateDoor(Player *o) {
    short t = o->doorTimer;

    if (t == 0x20) {
        SoundPlaySe(0xE);
    }
    if (t == 0xB0) {
        SoundPlaySe(0xF);
    }
    if (o->doorTimer == 0xC0) {
        o->bodyFrame = 0xEE;
        gStageFlags = (((unsigned short)gStageFlags) & 0x7FFF) | 0x4000;
        return;
    }
    t = o->doorTimer >> 3;
    if (t >= 0x13) {
        t = 0x12;
    }
    gDoorAngle = kDoorAnglePhases[t];
    switch (gDoorAngle) {
    case -1:
        gDoorAngle = (o->doorTimer - 0x28) * 0xF0 / 32;
        break;
    case -2:
        gDoorAngle = 0xF0 - (o->doorTimer - 0x80) * 0xF0 / 64;
        if (gDoorAngle < 0) {
            gDoorAngle = 0;
        }
        break;
    }
    if (t >= 3) {
        o->flags |= 1;
    }
    o->bodyFrame = t + 0xDB;
    o->depthOffset = kDoorPlayerDepth[t];
    o->doorTimer++;
}

void PlayerUpdateDeath(Player *o) {
    int y = o->y;
    short x;
    short yy;
    short i;
    short j;
    int r;
    int k;

    switch (o->deathMode) {
    default:
        if (--o->deathTimer == 0) {
            goto dead;
        }
        if (o->flags & 2) {
            o->vx = 0;
        }
        o->vy += 0x48;
        if (o->vy > 0x600) {
            o->vy = 0x600;
        }
        r = CollideMove16x32(o);
        if (!(r & 1)) {
            if (r & 0x8000) {
                o->vy = 0x100;
                o->flags |= 2;
            } else {
                o->flags &= ~2;
            }
            if (r & 0x4000) {
                o->vy = 0;
            }
            if (r & 0x3000) {
                o->vx = 0;
            }
            if ((o->y >> 8) >= gMapPixelHeight + 0xE0) {
                o->y = (gMapPixelHeight + 0xE0) << 8;
            }
            ObjectSplashAtWater(o, y, 2);
        }
        o->pixelX = (o->x >> 8) - (o->flags & 1);
        o->pixelY = o->y >> 8;
        k = 0;
        if (!(o->flags & 2)) {
            k = 1;
        }
        o->deathAnimTimer -= kDeathFrameSpeed[k][o->deathAnimStep];
        if (o->deathAnimTimer < 0) {
            o->deathAnimTimer = 0x80;
            o->deathAnimStep++;
        }
        o->bodyFrame = kDeathBodyFrames[k][o->deathAnimStep];
        break;
    case 1:
        if (--o->deathTimer == 0) {
        dead:
            o->deathMode = 0xFF;
            o->deathTimer = 0x78;
            o->flutterFlags = 3;
            o->vy = -0x280;
            gStageFlags &= 0x7FFF;
            ObjectSpawnInPuff(o->x, o->y, 0);
            break;
        }
        x = o->x >> 8;
        yy = o->y >> 8;
        for (i = 0; i < 0x10; i++) {
            if (MapIsRowBlocked16(x, yy - i)) {
                break;
            }
        }
        for (j = 0; j < 0x10; j++) {
            if (MapIsRowBlocked16(x, yy + j)) {
                break;
            }
        }
        if (j > 0) {
            o->y = (o->y & ~0xFF) + ((j - 0x10) << 8);
        } else if (i > 0) {
            o->y = (o->y & ~0xFF) + ((-0x10 - i) << 8);
        }
        if (o->crushHeight > i + j) {
            o->crushHeight = i + j;
        }
        if (o->crushHeight < 8) {
            o->deathTimer = 1;
        }
        o->bodyFrame = 0xF5;
        break;
    case 2:
        gStageFlags &= 0x7FFF;
        break;
    case 0xFF:
        if (--o->deathTimer == 0) {
            o->deathTimer = 1;
            o->flags &= 0x7FFF;
            break;
        }
        if (o->flutterFlags & 1) {
            o->vy += 0x20;
            if (o->vy >= 0xC0) {
                o->flutterFlags &= ~3;
            }
        } else {
            o->vy -= 8;
            if (o->vy < 0) {
                o->flutterFlags |= 1;
                o->flags ^= 1;
            }
        }
        if (o->flags & 1) {
            o->vx = o->vy + 0x80;
        } else {
            o->vx = -0x80 - o->vy;
        }
        o->x += o->vx;
        o->y += o->vy;
        if (o->flutterFlags & 1) {
            i = 0;
        } else if (o->vy < 0x60) {
            i = 2;
        } else {
            i = 1;
        }
        if (!(o->flags & 1)) {
            i = 2 - i;
        }
        o->bodyFrame = i + 0xFD;
        break;
    }
}

/* Player update: stick/buttons, ledge climb (0x1000), wall climb (0x2000), walk/jump, line pull, collision.
 * What mattered for the match:
 *  - gMapWidth is short (as defined in code_80018224.c). As u16 the climb loop loads it twice.
 *  - a few locals are reused for unrelated values, loop counters included. The target keeps all uses of
 *    each in one register: s4 (tile, dir, counters, stick, angle, collision flags) in $s4, s5 (retry
 *    counter, old unk30, speed step, angle, wall side) in $s5, t0 (map index, counter, tile) in $t0,
 *    y (wall-climb step, ledge-grab row) in $s1. The sharing is inferred from that.
 *  - the state blocks are left with break (do {} while (0)): the loop depth sets the ref weights that
 *    give o/s3/s4 = $s2/$s3/$s4, and jump.c moves the unk62 exit to the block's end. The exact wording
 *    of these blocks is inferred, most of all the inner one around the wall-climb step, for which the
 *    register weights are the only evidence.
 *  - statement order in the arm that starts the unk5C sequence (unk38, unk3A, unk6C, then the pointer
 *    into the map cells gMapBackCells).
 *  - MathLength2D is declared without parameter types: with its real short parameters the call
 *    does not match. */

short gPlayerInputPressed;
short gDoorTiles[4];
u8 *gMapShapes;
u8 *gMapAttrs;
short gMapWidth;
short gDoorPixelX;
short gDoorPixelY;

short MathLength2D();

void PlayerUpdate(Player *o) {
    BoxBody saved;
    int pad;
    int b;
    u16 old;
    int fy;
    short k;
    short y;
    int s0;
    int s3;
    short s4;
    short s5;
    short t0;
    short t1;
    short a3;
    int a2;
    int a1;
    int v;
    u16 fl;
    u8 t2;

    pad = ((int)gPadHeld);
    b = (pad >> 12) & 0xF;
    if (pad & 0x80) {
        b |= 0x20;
    }
    s0 = b;
    if (pad & 0x40) {
        s0 |= 0x10;
    }
    if (pad & 0xF) {
        if (pad & 8) {
            s0 |= 0x300;
        }
        if (pad & 2) {
            s0 |= 0x600;
        }
        if (pad & 4) {
            s0 |= 0x900;
        }
        if (pad & 1) {
            s0 |= 0xC00;
        }
    }
    old = o->inputHeld;
    fy = o->y;
    gPlayerInputHeld = o->inputHeld = s0;
    o->tumbleDirection = 0;
    o->depthOffset = 0;
    gPlayerInputPressed = o->inputPressed = s0 & ~old;
    o->prevVx = o->vx;
    o->prevVy = o->vy;
    if (!(o->flags & 0x8000)) {
        return;
    }
    k = 0;
    if (o->doorTimer) {
        PlayerUpdateDoor(o);
        return;
    }
    if (o->deathTimer) {
        PlayerUpdateDeath(o);
        return;
    }
    if (o->stunTimer) {
        if (o->stunKind) {
            o->hitCooldown = 0x3C;
        }
        gPlayerInputPressed = 0;
        gPlayerInputHeld = 0;
        if (--o->stunTimer == 0) {
            if (o->stunKind) {
                o->stunKind = 0;
                o->stunTimer = 0x3C;
            } else {
                SoundPlaySe(0xD);
                o->crouchTimer = 8;
            }
        }
    }
    if (o->hitCooldown) {
        o->hitCooldown--;
    }
    if (o->flags & 0x1000) {
        do {
            u16 *tbl;
            short x;
            short ty;
            short ny;
            short y6;

            if (o->stunTimer) {
                o->flags &= ~0x1000;
                break;
            }
            o->flags &= ~2;
            s4 = o->ledgeTimer >> 3;
            if (o->flags & 1) {
                s4 += 6;
            }
            s5 = 3;
            tbl = gTileAttrMoveY;
            x = kLedgeHandOffset[s4][0] + (o->x >> 8);
            ty = y6 = kLedgeHandOffset[s4][1] + (o->y >> 8);
            do {
                s4 = MapTestPoint(x, ty);
                if (s4 == 0) {
                    break;
                }
                ty += tbl[s4 & 0xFF];
            } while (--s5);
            if (s5 == 0) {
                o->flags &= ~0x1000;
                break;
            }
            s5 = 3;
            do {
                ny = ty + 1;
                s4 = MapTestPoint(x, ny);
                if (s4) {
                    break;
                }
                ty = ny;
            } while (--s5);
            if (s5 == 0) {
                o->flags &= ~0x1000;
                break;
            }
            o->floorAttr = s4 & 0xFF;
            s0 = o->x;
            s3 = o->y;
            o->vx = 0;
            o->vy = (ty - y6) << 8;
            if (CollideMove16x32(o) & 1) {
                goto dead;
            }
            if (s0 + o->vx != o->x || s3 + o->vy != o->y) {
                o->x = s0;
                o->y = s3;
                o->vy = 0;
                o->vx = 0;
                if (CollideMove16x32(o) & 1) {
                    goto dead;
                }
                o->flags &= ~0x1000;
                break;
            }
            o->vy = 0;
            o->vx = 0;
            s4 = gPlayerInputHeld & 1;
            if (gPlayerInputHeld & 4) {
                s4 = -1;
            }
            if (gPlayerInputHeld & 8) {
                s4 = (o->flags & 1) ? 1 : -1;
            }
            if (gPlayerInputHeld & 2) {
                s4 = (o->flags & 1) ? -1 : 1;
            }
            s5 = o->ledgeTimer;
            o->ledgeTimer += s4;
            if ((o->ledgeTimer & 7) >= 5) {
                if (s4 >= 0) {
                    o->ledgeTimer = (o->ledgeTimer & ~7) + 8;
                } else {
                    o->ledgeTimer = (o->ledgeTimer & ~7) + 4;
                }
            }
            if ((o->ledgeTimer ^ s5) & 0xFFF8) {
                if ((u16)o->ledgeTimer >= 0x30) {
                    o->flags &= ~0x1000;
                    break;
                }
                s4 = (u16)s4 >> 15;
                s5 = o->ledgeTimer >> 3;
                if (o->flags & 1) {
                    o->vx = -kLedgeClimbStep[s4][s5][0];
                } else {
                    o->vx = kLedgeClimbStep[s4][s5][0];
                }
                o->vy = kLedgeClimbStep[s4][s5][1];
            }
            s0 = o->x;
            s3 = o->y;
            if (CollideMove16x32(o) & 1) {
                goto dead;
            }
            if (s0 + o->vx != o->x || s3 + o->vy != o->y) {
                o->x = s0;
                o->y = s3;
                o->vy = 0;
                o->vx = 0;
                if (CollideMove16x32(o) & 1) {
                    goto dead;
                }
                o->flags &= ~0x1000;
                break;
            }
            o->vy = 0;
            o->vx = 0;
            o->bodyFrame = (o->ledgeTimer >> 3) + 0x15;
        } while (0);
        if (!(o->flags & 0x1000)) {
            o->flags &= 0xE8F9;
            o->walkDelay = 0;
            if (o->ledgeTimer >= 0) {
                o->flags |= 2;
            }
            o->animTimer = o->crouchTimer = o->ledgeTimer = 8;
        }
        goto tail;
    }
    if (o->ledgeTimer) {
        o->ledgeTimer--;
    }
    if (!(o->flags & 0x2000)) {
        do {
            if ((gPlayerInputHeld & 5) && (o->ropeState & 0xE000) <= 0x9FFF && o->catchProgress == 0) {
                if (gPlayerInputHeld & 1) {
                    t1 = o->pixelY;
                } else {
                    t1 = o->pixelY + 8;
                }
                if (t1 >= 0 && t1 < gMapPixelHeight) {
                    a3 = o->pixelX;
                    t0 = gMapWidth * (t1 >> 3) + (a3 >> 3);
                    if (gMapShapes[t0] != 0 || !(gMapAttrs[t0] - 1U < 2)) {
                        t0--;
                        a3 -= 8;
                        if (gMapShapes[t0] != 0 || !(gMapAttrs[t0] - 1U < 2)) {
                            break;
                        }
                    }
                    t2 = gMapAttrs[t0];
                    if (t2 == 2 && (!(gPlayerInputHeld & 1) || !(o->flags & 2))) {
                        break;
                    }
                    a3 = (a3 & ~7) + 8;
                    s0 = (a3 << 8) - (o->x - o->vx);
                    fl = o->flags;
                    k |= 0x8000;
                    if (fl & 2) {
                        if (o->pixelX < a3) {
                            o->flags = fl & ~1;
                            o->vx = 0x100;
                        } else {
                            o->flags = fl | 1;
                            o->vx = -0x100;
                        }
                    }
                    s3 = (a3 << 8) - (o->x + o->vx);
                    if ((s3 < -0x100 || s3 > 0x100) && (s0 ^ s3) >= 0) {
                        break;
                    }
                    o->flags = fl;
                    o->x = a3 << 8;
                    o->vy = 0;
                    o->vx = 0;
                    if (t2 == 1) {
                        o->y |= 0xFF;
                        o->flags = (o->flags & 0xC001) | 0x2000;
                        s4 = 0;
                        while (gMapShapes[t0] != 0 || gMapAttrs[t0] == 2) {
                            t0 -= gMapWidth;
                            if (t0 < 0) {
                                break;
                            }
                            s4++;
                        }
                        if (s4 & 1) {
                            o->flags |= 0x20;
                        }
                    } else {
                        MapCell *p;
                        short px;
                        short py;

                        o->y = t1 << 8;
                        o->floorAttr = 0;
                        o->doorTimer = 1;
                        o->x += 0x400;
                        for (s4 = 3; s4 > 0; s4--) {
                            if (gDoorTiles[s4] == t0) {
                                break;
                            }
                        }
                        px = a3 - 0x18;
                        py = t1 - 0x20;
                        gDoorPixelX = px;
                        gDoorPixelY = py;
                        o->exitIndex = s4;
                        gDoorAngle = 0;
                        gStageFlags |= 0x400;
                        o->pixelX = (o->x >> 8) - (o->flags & 1);
                        o->pixelY = o->y >> 8;
                        o->ropeState |= 0x180;
                        p = &gMapBackCells[(px >> 4) + 2 + ((py >> 4) + 1) * gMapBackWidth];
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
                        PlayerUpdateDoor(o);
                        return;
                    }
                }
            }
        } while (0);
    }
    if (o->flags & 0x2000) {
        if (o->stunTimer == 0) {
            do {
                short yy;

                s4 = gPlayerInputHeld & 0xF;
                o->vx = 0;
                if (s4 == 8 || s4 == 2) {
                    if (!(o->flags & 0x10)) {
                        break;
                    }
                    s4 = 1;
                }
                do {
                    y = (s4 << 6) & 0x100;
                    s0 = 0x800;
                    if (s4 & 1) {
                        y = -0x100;
                        s0 = -0x100;
                    }
                    if (y == 0) {
                        break;
                    }
                    if ((o->ropeState & 0x8000) &&
                        MapTestPoint((o->x >> 8) - (o->flags & 1), (o->y + y) >> 8)) {
                        y = 0;
                    }
                    o->y += y;
                } while (0);
                yy = (o->y + s0) >> 8;
                if ((u16)yy < (u16)gMapPixelHeight) {
                    t0 = (o->x >> 11) + gMapWidth * (yy >> 3) - 1;
                    if (gMapShapes[t0] != 0 || gMapAttrs[t0] == 1) {
                        goto L153FC;
                    }
                }
            } while (0);
        }
        PlayerLeaveLadder(o, fy);
    L153FC:
        if (o->flags & 0x2000) {
            s5 = ((o->y >> 8) + 0x10) >> 3;
            o->flags &= ~0x10;
            s4 = (o->x >> 11) + s5 * gMapWidth - 1;
            o->bodyFrame = ((o->y >> 8) % 20) * 8 / 20 + 0x1B;
            for (t0 = 2; t0 > 0; t0--) {
                if ((gMapShapes[s4] | gMapShapes[s4 + 1]) &&
                    !(gMapShapes[s4 - gMapWidth] | gMapShapes[s4 - gMapWidth + 1])) {
                    break;
                }
                s4 -= gMapWidth;
            }
            if (t0) {
                short d;

                d = (s5 + t0 - 2) * 8 - (o->y >> 8);
                if ((u16)d < 0x10) {
                    o->bodyFrame = kLadderTopFrames[d];
                    o->flags |= 0x10;
                }
            }
        }
        if ((o->y >> 8) >= gMapPixelHeight + 0xE0) {
            do {
                if (!(o->flags & 0x8000) || o->doorTimer || o->deathTimer) {
                    break;
                }
                o->deathTimer = 0x3C;
                o->deathAnimTimer = 2;
                o->bodyFrame = 0xEF;
                o->stunTimer = 0;
                o->deathMode = 0;
                o->ropeState |= 0x80;
                gStageFlags |= 0x400;
            } while (0);
        }
        goto tail;
    }
    if (o->flags & 2) {
        s4 = o->flags & 0xA00;
        if (s4) {
            s5 = (o->slopeSlideBoost >> 2) + 8;
            if (s4 == 0x200 && o->vx < 0x140) {
                o->vx += s5;
            }
            if (s4 == 0x800 && o->vx >= -0x13F) {
                o->vx -= s5;
            }
            o->vy += 9;
            if (o->vy > 0x600) {
                o->vy = 0x600;
            }
        } else {
            o->vy += 0x48;
            if (o->vy > 0x600) {
                o->vy = 0x600;
            }
        }
        if ((gPlayerInputHeld & 0xF) == 4) {
            if (o->crouchTimer < 4) {
                o->crouchTimer++;
            }
        } else if (o->crouchTimer) {
            o->crouchTimer--;
        }
        a2 = 0x46;
        a1 = gTileAttrBeltSpeed[o->floorAttr];
        s0 = 0x24;
        if (gTileAttrFlags[o->floorAttr] & 1) {
            if (o->flags & 0xF00) {
                s3 = o->vx + kSlideAccel[(o->flags & 0xF00) >> 8];
                if (s3 >= -0x400 && s3 <= 0x400) {
                    o->vx = s3;
                }
            }
            s0 = 4;
            a2 = 0x10;
        } else if (o->flags & 0xA00) {
            s0 = 0xC;
            a2 = 0x10;
        }
        if (o->crouchTimer) {
            s0 <<= 1;
        } else if (o->catchProgress) {
            s0 += s0 >> 1;
        }
        o->vx -= a1;
        if (o->vx > 0) {
            o->vx -= s0;
            if (o->vx < 0) {
                o->vx = 0;
            }
        } else {
            o->vx += s0;
            if (o->vx > 0) {
                o->vx = 0;
            }
        }
        a3 = o->vx * 3 / 16;
        if (a3 < 0) {
            a3 = -a3;
        }
        if (gPlayerInputHeld & 5) {
            if (o->walkDelay) {
                a2 = 0;
            }
        } else if (!(gPlayerInputHeld & 0xA)) {
            o->walkDelay = 8;
        } else if (o->walkDelay) {
            o->walkDelay--;
        }
        if (!(k & 0x8000)) {
            if ((gPlayerInputHeld & 8) && a2) {
                a3 = 0x40;
                if (o->vx >= -0x1DF) {
                    int dir;

                    dir = o->flags & 0xA00;
                    if (dir) {
                        if (dir == 0x200) {
                            o->vy -= a2;
                        }
                        if (dir == 0x800) {
                            o->vy += a2;
                        }
                        o->vx -= a2;
                        if (o->vx < -0x1E0) {
                            o->vx = -0x1E0;
                        }
                        if (++o->slopeSlideBoost < 0x80) {
                            o->slopeSlideBoost = 0x80;
                        }
                    } else {
                        o->vx -= a2;
                        if (o->vx < -0x1E0) {
                            o->vx = -0x1E0;
                        }
                    }
                }
                if (!(o->flags & 1) && !o->catchProgress) {
                    if (o->aimIndex < 0x20) {
                        o->aimIndex = (0x10 - o->aimIndex) & 0x1F;
                    }
                    o->flags |= 1;
                }
            }
            if ((gPlayerInputHeld & 2) && a2) {
                a3 = 0x40;
                if (o->vx < 0x1E0) {
                    int dir;

                    dir = o->flags & 0xA00;
                    if (dir) {
                        if (dir == 0x200) {
                            o->vy += a2;
                        }
                        if (dir == 0x800) {
                            o->vy -= a2;
                        }
                        o->vx += a2;
                        if (o->vx > 0x1E0) {
                            o->vx = 0x1E0;
                        }
                        if (++o->slopeSlideBoost < 0x80) {
                            o->slopeSlideBoost = 0x80;
                        }
                    } else {
                        o->vx += a2;
                        if (o->vx > 0x1E0) {
                            o->vx = 0x1E0;
                        }
                    }
                }
                if ((o->flags & 1) && !o->catchProgress) {
                    if (o->aimIndex < 0x20) {
                        o->aimIndex = (0x10 - o->aimIndex) & 0x1F;
                    }
                    o->flags &= ~1;
                }
            }
        }
        if (gPlayerInputHeld & 0xA) {
            o->slopeSlideBoost -= 8;
            if (o->slopeSlideBoost < 0) {
                o->slopeSlideBoost = 0;
            }
        }
        if (o->stunTimer && o->stunKind) {
            if (o->stunTimer & 7) {
                o->vx = (o->flags & 1) ? -0x40 : 0x40;
            } else {
                o->vx = (o->flags & 1) ? -0x200 : 0x200;
            }
        }
        s3 = o->vx;
        o->airSpeedLimit = o->vx = s3 + a1;
        if (o->airSpeedLimit < 0) {
            o->airSpeedLimit = -o->airSpeedLimit;
        }
        if (o->airSpeedLimit < 0x80) {
            o->airSpeedLimit = 0x80;
        }
        if (o->airSpeedLimit > 0x1E0) {
            o->airSpeedLimit = 0x1E0;
        }
        if (s3 == 0 && (a2 == 0 || !(gPlayerInputHeld & 0xA))) {
            o->flags &= ~4;
            if (o->castTimer & 0x1F) {
                if (o->flags & 1) {
                    s4 = 5 - o->ropeState;
                } else {
                    s4 = o->ropeState + 1;
                }
                if (s4 & 4) {
                    o->bodyFrame = (o->castTimer >> 2) + 0x33;
                } else {
                    o->bodyFrame = (o->castTimer >> 2) + 0x2B;
                }
            } else {
                o->bodyFrame = 8;
            }
        } else {
            o->flags |= 4;
            o->animTimer = (o->animTimer + a3) & 0x7FF;
            o->bodyFrame = o->animTimer >> 8;
        }
        if (o->crouchTimer) {
            if (o->crouchTimer < 4) {
                o->bodyFrame = 0x13;
            } else {
                o->bodyFrame = 0x14;
            }
        }
        if (gPlayerInputPressed & 0x10) {
            a2 = o->vy;
            o->slopeStickTimer = 0;
            o->vy = -0x400;
            v = o->flags & 0xA00;
            if (v) {
                if (v == 0x200) {
                    s0 = (o->vx + a2 * 2) * 2 / 5;
                    o->vx = s0 / 2 + 0x1CA;
                    o->vy = s0 - 0x394;
                }
                if (v == 0x800) {
                    s0 = (o->vx - a2 * 2) * 2 / 5;
                    o->vx = s0 / 2 - 0x1CA;
                    o->vy = -s0 - 0x394;
                }
            }
            if (gTileAttrFlags[o->floorAttr] & 1) {
                s4 = o->flags & 0x500;
                if (s4) {
                    if (s4 == 0x100) {
                        if (o->vx >= -0x200 && o->vx <= 0x200) {
                            o->vx = (o->vx * 4 + a2 * 2) / 5 + 0xC0;
                        }
                    }
                    if (s4 == 0x400) {
                        if (o->vx >= -0x200 && o->vx <= 0x200) {
                            o->vx = (o->vx * 4 - a2 * 2) / 5 - 0xC0;
                        }
                    }
                }
            }
            o->animTimer = 0;
            if ((k & 0x8000) && !(gPlayerInputHeld & 0xA)) {
                o->vx = 0;
            }
        }
    } else {
        o->vy += 0x48;
        if (o->vy > 0x600) {
            o->vy = 0x600;
        }
        if (o->animTimer < 0xF) {
            if (++o->animTimer == 0xF) {
                o->airSpeedLimit = 0x1E0;
            }
        }
        if (o->vx > 0) {
            o->vx--;
        }
        if (o->vx < 0) {
            o->vx++;
        }
        if (gPlayerInputHeld & 8) {
            if (-o->airSpeedLimit < o->vx) {
                o->vx -= 0x10;
                if (o->vx < -o->airSpeedLimit) {
                    o->vx = -o->airSpeedLimit;
                }
            }
        }
        if (gPlayerInputHeld & 2) {
            if (o->vx < o->airSpeedLimit) {
                o->vx += 0x10;
                if (o->airSpeedLimit < o->vx) {
                    o->vx = o->airSpeedLimit;
                }
            }
        }
        o->bodyFrame = (o->animTimer >> 2) + 0xB;
        if (o->animTimer >= 0xF && MathLength2D(o->vx, o->vy) >= 0x240) {
            int i;

            if (o->flags & 1) {
                s4 = MathAtan2(o->vx, o->vy);
            } else {
                s4 = MathAtan2(-o->vx, o->vy);
            }
            i = ((s4 + 0x280) & 0x300) >> 8;
            o->tumbleDirection = i + 1;
            o->bodyFrame = i + 0xF;
        }
    }
    if ((o->ropeState & 0xC000) == 0xC000) {
        s4 = o->ropeLength - o->ropeRestLength;
        if (s4 > 0) {
            short dx;
            struct { s16 x, y; u8 pad[12]; } *pa;

            if ((o->hookTarget & 0xF000) == 0x1000) {
                s4 = ((s4 * ((o->hookPullScale + 8) >> 4) >> 7) + s4) >> 1;
            }
            pa = (void *)&o->ropeNodes[o->ropeNodeCount];
            dx = pa[0].x - pa[1].x;
            s5 = MathAtan2(dx, pa[0].y - pa[1].y);
            if ((o->flags & 6) == 6) {
                if ((dx > 0 && (gPlayerInputHeld & 8)) || (dx < 0 && (gPlayerInputHeld & 2))) {
                    s4 = s4 / 4 + s4 / 8;
                }
            }
            if (s4 >= 0x20) {
                s4 = 0x20;
            }
            o->ropePullX = (kSinTable[s5] * (s4 * 6 / 4) + 0x40) / 128;
            o->vx += o->ropePullX;
            o->ropePullY = (kSinTable[(s5 - 0x100) & 0x3FF] * (s4 * 5 / 4) + 0x40) / 128;
            o->vy += o->ropePullY;
        }
    }
    if (o->flags & 2) {
        if (o->flags & 0xA00) {
            if ((u16)o->vy < 0x280) {
                o->vy = o->vy * 2 + 0x180;
                if (o->vy > 0x280) {
                    o->vy = 0x280;
                }
            }
        } else if (o->flags & 0x500) {
            int lim;

            s0 = o->vx;
            if (s0 < 0) {
                s0 = -s0;
            }
            lim = (s0 >> 1) + 0x140;
            if ((u32)o->vy < (u32)lim) {
                o->vy = lim;
            }
        } else if ((u16)o->vy < 0x140) {
            o->vy = 0x140;
        }
    }
    if (o->flags & 0xA00) {
        o->vx = o->vx * 31 / 32;
        if (o->vx < -0x400) {
            o->vx = -0x400;
        }
        if (o->vx > 0x400) {
            o->vx = 0x400;
        }
    } else {
        if (o->vx < -0x700) {
            o->vx = -0x700;
        }
        if (o->vx > 0x700) {
            o->vx = 0x700;
        }
    }
    if (o->vy < -0x600) {
        o->vy = -0x600;
    }
    if (o->vy > 0x600) {
        o->vy = 0x600;
    }
    if (o->flags & 0xC0) {
        if (o->flags & 0x80) {
            if (o->vx >= -0x100) {
                o->vx -= 0x40;
                if (o->vx < -0x100) {
                    o->vx = -0x100;
                }
            }
        }
        if (o->flags & 0x40) {
            if (o->vx <= 0x100) {
                o->vx += 0x40;
                if (o->vx > 0x100) {
                    o->vx = 0x100;
                }
            }
        }
    }
    saved = *(BoxBody *)o;
    s0 = CollideMove16x32(o);
    o->floorAttr = (s0 >> 16) & 0xFF;
    s4 = s0;
    if (s0 & 1) {
    dead:
        do {
            if (!(o->flags & 0x8000) || o->doorTimer || o->deathTimer) {
                break;
            }
            o->deathTimer = 0x3C;
            o->stunTimer = 0;
            o->ropeState |= 0x80;
            gStageFlags |= 0x400;
            SoundPlaySe(0xB);
            o->deathMode = 1;
            o->deathAnimTimer = 0x80;
            o->crushHeight = 0x20;
            o->deathAnimStep = 0;
            o->bodyFrame = 0xF5;
        } while (0);
        return;
    }
    o->flags &= 0xF03F;
    switch (s0 & 0xF00) {
    case 0x200:
        if (o->vx * 4 - o->vy * 2 <= 0) {
            o->slopeStickTimer = 3;
            o->slopeStickBits = s0 & 0xF00;
        } else {
            s4 = s0 & 0x7FFF;
        }
        break;
    case 0x800:
        if (o->vx * 4 + o->vy * 2 >= 0) {
            o->slopeStickTimer = 3;
            o->slopeStickBits = s0 & 0xF00;
        } else {
            s4 = s0 & 0x7FFF;
        }
        break;
    default:
        if (o->vy >= 0) {
            o->slopeStickTimer = 0;
        } else {
            s4 &= 0x7FFF;
        }
        break;
    }
    if (o->slopeStickTimer) {
        o->slopeStickTimer--;
        if (!(s4 & 0x8000)) {
            s4 = (s4 & 0xF0FF) | 0x8000 | o->slopeStickBits;
        }
    }
    if (s4 & 0x8000) {
        if ((saved.flags & 0xA02) == 2 && (s4 & 0xA00)) {
            o->vx /= 2;
        }
        o->flags |= s4 & 0xF00;
        a2 = o->vy;
        o->vy = 0x48;
        if (!(o->flags & 2)) {
            v = s4 & 0xA00;
            if (v) {
                if (v == 0x200) {
                    s0 = (o->vx + a2 * 2) * 2 / 5;
                    o->vx = s0 / 2;
                    o->vy = s0 + 0x100;
                }
                if (v == 0x800) {
                    s0 = (o->vx - a2 * 2) * 2 / 5;
                    o->vx = s0 / 2;
                    o->vy = -s0 + 0x100;
                }
            }
            if (gTileAttrFlags[o->floorAttr] & 1) {
                v = o->flags & 0x500;
                if (v) {
                    if (v == 0x100) {
                        s0 = (o->vx * 4 + a2 * 2) / 5;
                        o->vx = s0;
                        o->vy = s0 / 2 + 0x100;
                    }
                    if (v == 0x400) {
                        s0 = (o->vx * 4 - a2 * 2) / 5;
                        o->vx = s0;
                        o->vy = -s0 / 2 + 0x100;
                    }
                }
            }
            if ((gPlayerInputHeld & 0xF) == 4) {
                o->crouchTimer = 4;
                o->bodyFrame = 0x13;
            } else {
                o->crouchTimer = 0;
                o->bodyFrame = 8;
            }
            o->crouchPull = 0;
            if (o->stunTimer && !o->stunKind) {
                s0 = (o->stunTimer << 3) + 0x100;
                if (s0 >= 0x200) {
                    if (s0 > 0x400) {
                        s0 = 0x400;
                    }
                    o->vy = -s0;
                }
            }
        }
        o->flags |= 2;
        if (o->crouchTimer) {
            if (o->ropePullY >= 0) {
                o->crouchPull = 0;
            } else {
                o->crouchPull += o->ropePullY;
                if (o->crouchPull < -0x1800) {
                    o->crouchPull = -0x1800;
                }
            }
            if (o->crouchPull >> 7) {
                o->vy = ((o->crouchPull >> 7) & 0xFF) - 0x88;
            }
        } else {
            o->crouchPull = 0;
        }
    } else {
        o->flags &= ~2;
        if (saved.flags & 2) {
            o->animTimer = 0;
            o->bodyFrame = 0xB;
            if (o->stunTimer && o->stunKind) {
                o->vx = (o->flags & 1) ? -0x80 : 0x80;
            }
        }
    }
    if ((s4 & 0x4000) && o->vy < 0) {
        o->vy = 0;
        o->flags |= s4 & 0xC0;
    }
    if (s4 & 0x3000) {
        if (o->stunTimer && o->stunKind) {
            if (s4 & 0x1000) {
                o->flags |= 1;
            }
            if (s4 & 0x2000) {
                o->flags &= ~1;
            }
            o->vx = 0;
        } else {
            o->vx = 0;
            if (o->vy >= 0 && !(s4 & 0x8000) && !(gPlayerInputHeld & 4) && !o->catchProgress && !o->ledgeTimer) {
                do {
                    short m;
                    short xs;

                    m = s4 & 0x1000;
                    if (m && !(gPlayerInputHeld & 2)) {
                        break;
                    }
                    if ((s4 & 0x2000) && !(gPlayerInputHeld & 8)) {
                        break;
                    }
                    s5 = m ? 7 : 0;
                    if (s5) {
                        xs = (o->x + 0xA00) >> 8;
                    } else {
                        xs = (o->x - 0xA01) >> 8;
                    }
                    s0 = o->y >> 8;
                    y = s0;
                    if (MapTestPoint(xs, s0 - 8)) {
                        break;
                    }
                    t0 = MapTestPoint(xs, s0);
                    if (t0 == 0) {
                        break;
                    }
                    if (kTileColumnMasks[(t0 >> 8) & 0x7F][s5] & 1) {
                        y = (s0 & ~7) - 1;
                        t0 = MapTestPoint(xs, y);
                    }
                    if (s5) {
                        s3 = ((xs & 0xFFF8) << 8) - 0x800;
                    } else {
                        s3 = ((xs & 0xFFF8) << 8) + 0x1001;
                    }
                    s0 = ((y & 0xFFF8) + kLedgeHangOffsetY[s5 & 1][(t0 >> 8) & 0x7F]) << 8;
                    if (MapIsBoxBlocked16x32(s3 >> 8, s0 >> 8)) {
                        break;
                    }
                    if (MapIsBoxBlocked16x32(s5 ? (s3 >> 8) + 1 : (s3 >> 8) - 1, (s0 >> 8) - 0x16)) {
                        break;
                    }
                    o->x = s3;
                    o->y = s0;
                    o->ledgeTimer = 0;
                    o->flags = (o->flags | 0x1001) ^ (s5 & 1);
                } while (0);
            }
        }
    }
    if (o->stunTimer) {
        if (o->stunKind) {
            o->bodyFrame = ((o->stunTimer >> 3) & 3) + 0xF9;
        } else if ((o->flags & 6) == 2) {
            o->bodyFrame = 0xF8;
        } else {
            o->bodyFrame = (o->vy < 0) ? 0xF6 : 0xF7;
        }
    }
    if ((o->y >> 8) >= gMapPixelHeight + 0xE0) {
        do {
            if (!(o->flags & 0x8000) || o->doorTimer || o->deathTimer) {
                break;
            }
            o->deathTimer = 0x3C;
            o->deathAnimTimer = 2;
            o->bodyFrame = 0xEF;
            o->stunTimer = 0;
            o->deathMode = 0;
            o->ropeState |= 0x80;
            gStageFlags |= 0x400;
        } while (0);
        return;
    }
    if (gTileAttrFlags[o->floorAttr] & 4) {
        do {
            if (o->prevVy < 0 || !(o->flags & 0x8000) || o->doorTimer || o->deathTimer) {
                break;
            }
            o->deathTimer = 0x3C;
            o->stunTimer = 0;
            o->ropeState |= 0x80;
            gStageFlags |= 0x400;
            SoundPlaySe(8);
            o->deathAnimTimer = 0x80;
            o->deathMode = 0;
            o->deathAnimStep = 0;
            o->bodyFrame = 0xEF;
        } while (0);
    }
tail:
    ObjectSplashAtWater(o, fy, 2);
    o->pixelX = (o->x >> 8) - (o->flags & 1);
    o->pixelY = o->y >> 8;
}
