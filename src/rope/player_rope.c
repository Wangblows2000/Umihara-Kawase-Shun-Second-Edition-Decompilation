/* The fishing line of the player: state of the line for each frame (cast, flight, hooked, drawing in), the torn-off
   lure, drawing. The solver for the bends is in rope.c. Also here: start position, start of the death sequence and
   of the door drawing. */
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

/* Defined here: reached through $gp */
short gMapPixelWidth;
short gMapPixelHeight;
short gDoorAngle;
short gDoorPixelX;
short gDoorPixelY;
short gDrawBufferIndex;

#ifndef DREAMCAST /* the headers have the real types there */
int MathAtan2(); /* does not match with the short parameters and result of the definition */
#endif

/* Puts the player at the start position of the map (pixels), settles him on the floor with one box move and gives
   him the speed of a belt there. Old-style definition because the header declares no parameters. */
void PlayerPlaceAtStart(x, y, facingLeft)
short x, y, facingLeft;
{
    int hit;

    gPlayer.x = x << 8;
    gPlayer.y = (y << 8) - 0x800;
    gPlayer.vy = PLAYER_MAX_FALL_SPEED;
    gPlayer.flags = (gPlayer.flags & (u16)~PLAYER_FACING_LEFT) | (facingLeft != 0);
    hit = CollideMove16x32(&gPlayer);
    if (hit & HIT_FLOOR) {
        gPlayer.flags |= PLAYER_ON_GROUND;
    }
    gPlayer.floorAttr = HIT_FLOOR_ATTR(hit);
    gPlayer.vx = gTileAttrBeltSpeed[gPlayer.floorAttr];
    gPlayer.vy = 0;
    gPlayer.pixelX = (gPlayer.x >> 8) - (gPlayer.flags & PLAYER_FACING_LEFT);
    gPlayer.pixelY = gPlayer.y >> 8;
}

/* Starts the death sequence unless the player is dying or in a door already. type: DEATH_BY_*. PlayerUpdate has a
   copy of this for the ways to die that it finds itself. */
void PlayerStartDeath(Player *o, short type) {
    if ((o->flags & PLAYER_ACTIVE) && !o->doorTimer && !o->deathTimer) {
        o->deathTimer = PLAYER_DEATH_FRAMES;
        o->stunTimer = 0;
        o->ropeState |= ROPE_LET_GO;
        gStageFlags |= STAGE_FLAG_CLOCK_STOPPED;
        switch (type) {
        case DEATH_BY_CRUSH:
            SoundPlaySe(SE_PLAYER_CRUSHED);
            o->deathMode = DEATH_MODE_CRUSHED;
            o->deathAnimTimer = 0x80;
            o->crushHeight = 0x20;
            o->deathAnimStep = 0;
            o->bodyFrame = PLAYER_FRAME_CRUSHED;
            break;
        case DEATH_BY_ENEMY:
        case 1: /* not used by a caller */
        case DEATH_BY_TIME:
            SoundPlaySe(SE_PLAYER_DEATH);
            o->deathAnimTimer = 0x80;
            o->deathMode = DEATH_MODE_FALL_OVER;
            o->deathAnimStep = 0;
            o->bodyFrame = PLAYER_FRAME_DEATH_FIRST;
            break;
        case DEATH_BY_FALL:
            o->deathAnimTimer = 2;
            o->deathMode = DEATH_MODE_FALL_OVER;
            o->bodyFrame = PLAYER_FRAME_DEATH_FIRST;
            break;
        }
    }
}

/* Starts the drawing of an opening door for a player position at the door (pixels). Not called: PlayerUpdate has
   the same code. */
void DoorStartOpening(short x, short y) {
    MapCell *cells;
    int i;

    x -= 24;
    y -= 32;
    gDoorPixelX = x;
    gDoorAngle = 0;
    gDoorPixelY = y;
    i = ((y >> 4) + 1) * gMapBackWidth + 2;
    cells = &gMapBackCells[(x >> 4) + i];
    DOOR_ROW_OPEN(cells);
    cells += gMapBackWidth;
    DOOR_ROW_OPEN(cells);
    cells += gMapBackWidth;
    DOOR_ROW_OPEN(cells);
}

void PlayerUpdateMain(void) {
    PlayerUpdate(&gPlayer);
}

/* Marks all buttons as held, so that those held at the start of a stage do not count as pressed. */
void PlayerMaskHeldPad(void) {
    gPlayerPadHeld[0] = -1;
}

/* Clears the state of the line and the lure and fills gLureEyeOffsets. */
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
        gLureEyeOffsets[i].x = kSinTable[((i << 5) + ANGLE_QUARTER) & ANGLE_MASK] * 14 / 1024;
        gLureEyeOffsets[i].y = kSinTable[(i << 5) & ANGLE_MASK] * 14 / 1024;
    }
}

/* The torn line lets the lure fly off along its first segment. */
void RopeDetachLure(Player *o) {
    short angle;

    angle = MathAtan2(o->ropeNodes[1].x - o->ropeNodes[2].x, o->ropeNodes[1].y - o->ropeNodes[2].y);
    o->lostLureVx = (kSinTable[angle & ANGLE_MASK] + 8) >> 4;
    o->lostLureVy = (kSinTable[(angle - ANGLE_QUARTER) & ANGLE_MASK] + 8) >> 4;
    o->lostLureX = o->ropeNodes[0].x << 4;
    o->lostLureY = o->ropeNodes[0].y << 4;
    o->lostLureAngle = (o->ropeNodes[0].flags & ROPE_NODE_ANGLE_MASK) | 0x8000;
    o->lostLureSpin = (o->lostLureVx < 0) ? 0x30 : -0x30;
}

/* ---- Inline bodies of the functions of the same name below ---- */

static inline int RopeCheckBreakInline(Player *o) {
    if (o->ropeState & ROPE_BREAK_WANTED) {
        o->ropeState = (o->ropeState & ~ROPE_BREAK_WANTED) | ROPE_BROKEN;
        SoundPlaySe(SE_LINE_BREAK);
        RopeDetachLure(o);
        return 1;
    }
    return 0;
}

static inline void RopeReleaseInline(Player *o) {
    Object *obj;

    if (o->hookTarget && (o->hookTarget & 0xF000) == ROPE_TARGET_OBJECT) {
        obj = &gObjects[o->hookTarget & 0xFF];
        if (obj->hookState && obj->hookState != HOOK_STATE_HELD) {
            ObjectPlayStunSound(obj);
        }
        obj->hookState = HOOK_STUN_FRAMES;
        obj->flags &= ~(OBJ_NO_HOOK | OBJ_SLOPE_MASK);
    }
    o->ropeState &= ~(ROPE_HOOKED | ROPE_FLYING);
}

const char kRopeErrorText[16] = ":\n:ERROR!!\n:\n";

/* RopeUpdate with a debug message when it fails. */
static inline void RopeSolve(Player *o, int angle) {
    if (RopeUpdate(o, angle)) {
        DebugPrintf(kRopeErrorText);
    }
}

static inline void RopeSolveAndReleaseInline(Player *o) {
    RopeSolve(o, 0);
    o->ropeRestLength = o->ropeLength;
    RopeCheckBreak(o);
    RopeReleaseInline(o);
}

/* The line for one frame, by ropeState:
    - not out: a cast starts when the button was pressed and the player is free to do it;
    - ROPE_HOOKED: UP makes the line longer, DOWN shorter; it breaks when it is stretched too far for some time and
      lets go when the button is released;
    - ROPE_FLYING: the lure flies 4 steps in its direction until it meets a wall or an object, the line is
      ROPE_CAST_LENGTH long or the button is released;
    - only ROPE_OUT: the line is drawn in by 8 pixels from the lure end; when a bend is reached while the cast
      button is held, the lure hooks there again.
   A torn-off lure falls independently of that.
   Without effect, but needed for the match: castTimer is set to 1 twice, total starts with 0, m takes over
   nodes[1].y at the end and the rest of the length goes through a short. */
void PlayerUpdateRope(Player *o) {
    RopeNode *nodes;
    Object *obj;
    short d, i, oldLength, n;
    short x, y, bestIndex;
    u16 best;
    short fractionX, fractionY;
    u16 stepX, stepY;
    u16 v;
    short removed;
    short t;
    int angle;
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
        /* lostLureY has 4 fraction bits, not 8: the lure is removed only 16 times further down (as in the original) */
        if ((o->lostLureY >> 8) > gMapPixelHeight + 0x20) {
            o->lostLureAngle = 0;
        }
    }
    if (o->inputPressed & PLAYER_INPUT_CAST_ANY) {
        o->ropeState |= ROPE_CAST_WANTED;
        o->castInput = o->inputHeld;
    }
    if (!(o->inputHeld & PLAYER_INPUT_CAST_ANY)) {
        o->ropeState &= ~ROPE_CAST_WANTED;
    }

    /* ---- not out ---- */
    if (!(o->ropeState & ROPE_OUT)) {
        if (o->castTimer) {
            if (o->castTimer >= 29) {
                o->castTimer = 0;
            } else {
                if (o->castTimer >= 5) {
                    o->castTimer = 4;
                }
                o->castTimer--;
            }
        }
        if ((o->ropeState & ROPE_CAST_WANTED) &&
            (o->flags & (PLAYER_ACTIVE | PLAYER_ON_LADDER | PLAYER_ON_LEDGE)) == PLAYER_ACTIVE &&
            o->catchProgress == 0 && o->doorTimer == 0 && o->deathTimer == 0 && o->stunTimer < 0x50 &&
            o->stunKind == PLAYER_HIT_DAZE) {
            n = ((u16)o->castInput >> 8) & 0xF; /* PLAYER_INPUT_CAST_UP ... as directions */
            if (n == 0) {
                n = o->castInput & PLAYER_INPUT_DIRECTIONS;
            }
            n = kPadToDirection[n];
            if (n == -1) {
                n = (o->flags & PLAYER_FACING_LEFT) << 2;
            }
            o->ropeState = n | (ROPE_OUT | ROPE_FLYING);
            o->unk6E = 0;
            o->ropeNodes[0].x = o->ropeNodes[0].contactX = o->ropeNodes[0].prevX =
                o->ropeNodes[1].x = o->ropeNodes[1].contactX = o->ropeNodes[1].prevX = o->pixelX;
            o->ropeNodes[0].y = o->ropeNodes[0].contactY = o->ropeNodes[0].prevY =
                o->ropeNodes[1].y = o->ropeNodes[1].contactY = o->ropeNodes[1].prevY = o->pixelY;
            o->ropeNodes[0].flags = kCastStartAngle[n];
            o->ropeNodes[0].tileAttr = 0;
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
            SoundPlaySe(SE_CAST);
            RopeSolve(o, 0);
            o->ropeRestLength = o->ropeLength;
            RopeCheckBreakInline(o);
        }
        return;
    }
    if (o->castTimer < 0x20) {
        o->castTimer++;
    }

    /* ---- hooked ---- */
    if (o->ropeState & ROPE_HOOKED) {
        if (!(o->inputHeld & PLAYER_INPUT_CAST_ANY) || (o->ropeState & ROPE_LET_GO)) {
            RopeSolveAndReleaseInline(o);
            return;
        }
        if (o->hookTarget && (o->hookTarget & 0xF000) == ROPE_TARGET_OBJECT) {
            obj = &gObjects[o->hookTarget & 0xFF];
            o->ropeNodes[0].x = obj->pixelX + o->hookOffsetX;
            o->ropeNodes[0].y = obj->pixelY + o->hookOffsetY;
        }
        /* reeling: n = direction held for more than 4 frames; after 6 frames 2 pixels per frame */
        d = (o->inputHeld & PLAYER_INPUT_DIRECTIONS) | ((o->flags & PLAYER_ON_GROUND) << 3);
        oldLength = o->ropeRestLength;
        if (d == o->reelInput) {
            if (o->reelHoldTime < 4) {
                o->reelHoldTime++;
                n = 0;
            } else {
                n = d & PLAYER_INPUT_DIRECTIONS;
                if (o->reelHoldTime < 8) {
                    o->reelHoldTime++;
                }
            }
        } else {
            o->reelInput = d;
            o->reelHoldTime = 0;
            n = 0;
        }
        if (n == PLAYER_INPUT_UP) {
            o->ropeRestLength += (o->reelHoldTime < 6) ? 1 : 2;
            if (o->ropeRestLength >= ROPE_REST_LENGTH_MAX) {
                o->ropeRestLength = ROPE_REST_LENGTH_MAX;
            }
        }
        if (n == PLAYER_INPUT_DOWN) {
            i = o->ropeRestLength;
            o->ropeRestLength -= (o->reelHoldTime < 6) ? 1 : 2;
            if (o->ropeRestLength < 0 && (o->hookTarget & 0xF000) != ROPE_TARGET_OBJECT) {
                o->ropeRestLength = 0;
            }
            /* slower or not at all when the line is stretched already */
            if (o->ropeRestLength - o->ropeLength < -8) {
                if (o->ropeRestLength - o->ropeLength < -0x18) {
                    o->ropeRestLength = i;
                } else if (o->flags & PLAYER_ON_GROUND) {
                    o->ropeRestLength++;
                }
            }
        }
        if (oldLength == o->ropeRestLength) {
            o->reelFrames = 0;
        } else {
            o->reelFrames++;
        }
        RopeSolve(o, 0);
        if (RopeCheckBreakInline(o)) {
            RopeReleaseInline(o);
            return;
        }
        t = o->ropeLength - o->ropeRestLength - 0x3C;
        if (t >= 0) {
            o->overstretch += t;
            if (o->overstretch >= 0x40) {
                o->ropeState = (o->ropeState & ~(ROPE_HOOKED | ROPE_FLYING)) | ROPE_BROKEN;
                SoundPlaySe(SE_LINE_BREAK);
                RopeDetachLure(o);
                RopeReleaseInline(o);
                return;
            }
        } else {
            o->overstretch = 0;
        }
        if (gTileAttrFlags[o->ropeNodes[0].tileAttr] & TILE_ATTR_NO_HOOK) {
            RopeReleaseInline(o);
        }
        return;
    }

    /* ---- flying ---- */
    if (o->ropeState & ROPE_FLYING) {
        /* out of a tile that moved over the lure */
        for (i = 8; i != 0; i--) {
            n = MapTestPoint(o->ropeNodes[0].x, o->ropeNodes[0].y);
            if (n == 0) {
                break;
            }
            o->ropeNodes[0].y += gTileAttrMoveY[TILE_HIT_ATTR(n)];
            if (i == 1) {
                DebugPrintf(kRopeErrorText);
            }
        }
        d = o->ropeState & ROPE_DIR_MASK;
        if (o->ropeState & 1) {
            /* diagonal */
            fractionX = 0xC8;
            fractionY = 0xA0;
        } else {
            fractionX = fractionY = 0x100;
        }
        x = o->ropeNodes[0].x;
        y = o->ropeNodes[0].y;
        stepX = kDirectionX[d];
        stepY = kDirectionY[d];
        for (i = 4; i != 0; i--) {
            o->castStepX -= fractionX;
            if (o->castStepX < 0) {
                o->castStepX += 0x100;
                x += stepX;
            }
            o->castStepY -= fractionY;
            if (o->castStepY < 0) {
                o->castStepY += 0x100;
                y += stepY;
            }
            if ((u16)x >= (u16)gMapPixelWidth) {
                RopeSolveAndReleaseInline(o);
                return;
            }
            n = MapTestPoint(x, y);
            if (n) {
                if (y < -12 || y >= gMapPixelHeight + 12 || (gTileAttrFlags[TILE_HIT_ATTR(n)] & TILE_ATTR_NO_HOOK)) {
                    SoundPlaySe(SE_HOOK_WALL);
                    RopeSolveAndReleaseInline(o);
                    return;
                }
                /* hooks the wall; d = direction of the last step */
                o->hookTarget = 0;
                o->ropeState = (o->ropeState & ~(ROPE_HOOKED | ROPE_FLYING)) | ROPE_HOOKED;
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
                o->ropeState = (o->ropeState & ~ROPE_DIR_MASK) | d;
                o->ropeNodes[0].contactX = o->ropeNodes[0].x + kDirectionX[d];
                o->ropeNodes[0].contactY = o->ropeNodes[0].y + kDirectionY[d];
                RopeSolve(o, 0);
                o->ropeRestLength = o->ropeLength;
                if (RopeCheckBreakInline(o)) {
                    RopeReleaseInline(o);
                    return;
                }
                o->ropeNodes[0].tileAttr = MapTestPoint(o->ropeNodes[0].contactX, o->ropeNodes[0].contactY);
                SoundPlaySe(SE_HOOK_WALL);
                return;
            }
            o->ropeNodes[0].x = x;
            o->ropeNodes[0].y = y;
        }
        /* the nearest object; the time that a stunned one has left counts as distance too */
        best = 0xFFFF;
        for (n = bestIndex = 0; n < OBJECT_MAX; n++) {
            if ((gObjects[n].flags & (OBJ_ACTIVE | OBJ_NO_HOOK)) == OBJ_ACTIVE) {
                obj = &gObjects[n];
                x = obj->pixelX - o->ropeNodes[0].x;
                if (x < 0) {
                    x = -x;
                }
                y = obj->pixelY + obj->boxOffsetY - o->ropeNodes[0].y;
                if (y < 0) {
                    y = -y;
                }
                if (x + y < 0x100) {
                    v = obj->hookState + ((x + y) << 4);
                    if (best > v) {
                        best = v;
                        bestIndex = n;
                    }
                }
            }
        }
        if (best != 0xFFFF) {
            obj = &gObjects[bestIndex];
            if ((u16)(obj->halfWidth + (obj->pixelX - o->ropeNodes[0].x)) <= obj->halfWidth * 2 &&
                (u16)(obj->halfHeight + (obj->pixelY + obj->boxOffsetY - o->ropeNodes[0].y)) <= obj->halfHeight * 2) {
                o->hookTarget = bestIndex | ROPE_TARGET_OBJECT;
                if (obj->hookState >= 0) {
                    obj->hookState = HOOK_STATE_HOOKED;
                }
                o->catchProgress = 0;
                /* place of the hook on the object, limited by its type */
                t = o->ropeNodes[0].x - obj->pixelX;
                o->hookOffsetX = t;
                n = t;
                if (t < 0) {
                    n = -t;
                }
                if (obj->def->hookMaxX < n) {
                    v = obj->def->hookMaxX;
                    if (t < 0) {
                        v = -v;
                    }
                    o->hookOffsetX = v;
                }
                t = o->ropeNodes[0].y - obj->pixelY;
                o->hookOffsetY = t;
                n = t;
                if (t < 0) {
                    n = -t;
                }
                if (obj->def->hookMaxY < n) {
                    v = obj->def->hookMaxY;
                    if (t < 0) {
                        v = -v;
                    }
                    o->hookOffsetY = v;
                }
                o->ropeNodes[0].tileAttr = 0;
                o->ropeState = (o->ropeState & ~(ROPE_HOOKED | ROPE_FLYING)) | ROPE_HOOKED;
                RopeSolve(o, 0);
                o->ropeRestLength = o->ropeLength;
                SoundPlaySe(SE_HOOK_OBJECT);
                return;
            }
        }
        RopeSolve(o, 0);
        o->ropeRestLength = o->ropeLength;
        if ((o->inputHeld & PLAYER_INPUT_CAST_ANY) && !(o->ropeState & ROPE_LET_GO) &&
            o->ropeLength < ROPE_CAST_LENGTH) {
            return;
        }
        RopeReleaseInline(o);
        return;
    }

    /* ---- drawing in: m = change of the first segment, at the lure end ---- */
    o->ropeLength -= 8;
    if (o->ropeLength < 0) {
    drawnIn:
        o->hookTarget = 0;
        o->ropeState &= ROPE_CAST_WANTED;
        return;
    }
    m = -8;
    removed = 0;
    for (;;) {
        len = o->ropeNodes[1].length;
        if (len + (short)m < 0) {
            /* the first segment is used up: remove it */
            if (--o->ropeNodeCount == 0) {
                goto drawnIn;
            }
            m += len;
            nodes = &o->ropeNodes[1];
            for (i = 0; i <= o->ropeNodeCount; i++) {
                nodes[i] = nodes[i + 1];
            }
            removed = 1;
            continue;
        }
        d = len + m;
        o->ropeNodes[1].length = d;
        if ((o->inputHeld & PLAYER_INPUT_CAST_ANY) &&
            !(o->ropeState & (ROPE_CAST_WANTED | ROPE_BROKEN | ROPE_NO_REHOOK)) && !(o->flags & PLAYER_ON_LADDER) &&
            !(*(gTileAttrFlags + o->ropeNodes[1].tileAttr) & TILE_ATTR_NO_HOOK)) { /* with [] it does not match */
            if ((u8)d < 2) {
                m = (short)~(u8)d; /* -1 - d: also remove the rest of 0 or 1 */
                continue;
            }
            if (removed) {
                /* hook again at the bend; d = direction from it to the tile it touches */
                o->hookTarget = 0;
                nodes = o->ropeNodes;
                nodes[0].x = nodes[1].x;
                nodes[0].y = nodes[1].y;
                angle = MathAtan2(nodes[2].x - nodes[1].x, nodes[2].y - nodes[1].y);
                nodes[0].flags =
                    (nodes[0].flags & ~(ROPE_NODE_WRAPPED | ROPE_NODE_SHAPE_MASK | ROPE_NODE_ANGLE_MASK)) |
                    (((angle - 0xF8) >> 2) & 0xFC);
                nodes[0].tileAttr = nodes[1].tileAttr;
                if (nodes[1].contactX != nodes[1].x) {
                    d = (nodes[1].contactX < nodes[1].x) << 2;
                } else {
                    d = 6;
                    if (nodes[1].contactY >= nodes[1].y) {
                        d = 2;
                    }
                }
                o->ropeState = (o->ropeState & ~ROPE_DIR_MASK) | d;
                nodes[0].contactX = o->ropeNodes[0].x + kDirectionX[d];
                nodes[0].contactY = o->ropeNodes[0].y + kDirectionY[d];
                nodes[1].flags &= ~ROPE_NODE_WRAPPED;
                RopeSolve(o, 0xFFFF); /* bit 15: the next free angle for the lure */
                if (RopeCheckBreakInline(o)) {
                    RopeReleaseInline(o);
                    return;
                }
                o->ropeState = (o->ropeState & ~(ROPE_HOOKED | ROPE_FLYING)) | ROPE_HOOKED;
                o->ropeRestLength = o->ropeLength;
                SoundPlaySe(SE_HOOK_WALL);
                return;
            }
        }
        break;
    }
    /* shorten the first segment and turn the lure along it */
    nodes = o->ropeNodes;
    x = nodes[1].x - nodes[2].x;
    total = len;
    len = x * nodes[1].length / total;
    nodes[1].x = nodes[2].x + len;
    m = (u16)nodes[1].y;
    y = m - nodes[2].y;
    nodes[1].y = nodes[2].y + y * nodes[1].length / total;
    nodes[1].flags = (nodes[1].flags & ~ROPE_NODE_WRAPPED) | ROPE_NODE_MOVED;
    angle = MathAtan2(x, y);
    RopeSolve(o, (angle + ANGLE_QUARTER) & ANGLE_MASK);
    o->ropeState = (o->ropeState & ~ROPE_DIR_MASK) | (((o->ropeNodes[0].flags + 0x90) & 0xE0) >> 5);
}

/* entries of the ordering table: the line with the lure on it, a torn-off lure in front of the map */
#define OT_LINE (DEPTH_PLAYER + 5)
#define OT_LOST_LURE (DEPTH_FRONT + 5)

/* Draws the lure at screen position (x, y): the hook for the direction (0-7) and the body for the angle (64 =
   full turn). The position is compared with the size of the map, not of the screen, as in the original. */
void LureDraw(Player *o, short x, short y, short angle, short direction, short otIndex) {
    LureCell *cell;
    short u, v, w, h, sx, sy;
    short i;

    if (x < -31 || x >= gMapPixelWidth + 32 || y < -31 || y >= gMapPixelHeight + 32) {
        return;
    }
    cell = &kLureHookCells[direction & 7];
    u = cell->u;
    v = cell->v;
    w = cell->w;
    h = cell->h;
    sx = x + cell->x;
    sy = y + cell->y;
    i = ((angle + 1) >> 1) & 0x1F;
    setXY0(&o->lureHookSprites[gDrawBufferIndex], sx, sy);
    setWH(&o->lureHookSprites[gDrawBufferIndex], w, h);
    setUV0(&o->lureHookSprites[gDrawBufferIndex], u - 0x80, v + 0x30);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[otIndex], &o->lureHookSprites[gDrawBufferIndex]);
    cell = &kLureBodyCells[i];
    u = cell->u;
    v = cell->v;
    w = cell->w;
    h = cell->h;
    sx = x + cell->x;
    sy = y + cell->y;
    setXY0(&o->lureBodySprites[gDrawBufferIndex], sx, sy);
    setWH(&o->lureBodySprites[gDrawBufferIndex], w, h);
    setUV0(&o->lureBodySprites[gDrawBufferIndex], u - 0x80, v + 0x30);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[otIndex], &o->lureBodySprites[gDrawBufferIndex]);
    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[otIndex], &o->lureDrawModes[gDrawBufferIndex]);
}

/* screen position of a map point in the plane of the player */
#define PROJECT_X(x) (((x) - gCameraXByDepth[DEPTH_FRONT]) * (DEPTH_PLAYER + 0x20) / 64 + SCREEN_WIDTH / 2)
#define PROJECT_Y(y) (((y) - gCameraYByDepth[DEPTH_FRONT]) * (DEPTH_PLAYER + 0x20) / 64 + SCREEN_HEIGHT / 2)

/* Draws the lure and the line: up to ROPE_LINE_MAX pieces in two colors that change every 16 pixels. The stripes
   belong to the length without tension, so they stretch with the line and move when it is reeled. */
void RopeDraw(Player *o) {
    LINE_F2 *line;
    RopeNode *node;
    short linesLeft, lengthBefore;
    RopeNode *nextNode;
    short i, length, restLength;
    short x, y, nx, ny, start, end, len, dx, dy, pos, next;
    short sx, sy;
    u16 state;

    state = o->ropeState;
    if (o->ropeState & ROPE_OUT) {
        if (state & ROPE_BROKEN) {
            if (o->lostLureAngle & 0x8000) {
                sx = PROJECT_X(o->lostLureX >> 4);
                sy = PROJECT_Y(o->lostLureY >> 4);
                LureDraw(o, sx, sy, (o->lostLureAngle + 2) >> 2, (o->lostLureAngle - o->lostLureSpin * 2) >> 5,
                    OT_LOST_LURE);
            }
        } else {
            sx = PROJECT_X(o->ropeNodes[0].x);
            sy = PROJECT_Y(o->ropeNodes[0].y);
            LureDraw(o, sx, sy, (o->ropeNodes[0].flags + 2) >> 2, state & ROPE_DIR_MASK, OT_LINE);
        }
        linesLeft = ROPE_LINE_MAX;
        line = o->ropeLines[gDrawBufferIndex];
        nextNode = &o->ropeNodes[1];
        lengthBefore = 0;
        length = o->ropeLength - 12; /* without the lure */
        if (length <= 0) {
            length = 1;
        }
        restLength = o->ropeRestLength;
        if (restLength <= 0) {
            restLength = 1;
        }
        i = 1;
        node = &o->ropeNodes[0];
        x = o->ropeNodes[0].x + gLureEyeOffsets[((node->flags + 4) >> 3) & 0x1F].x;
        y = o->ropeNodes[0].y + gLureEyeOffsets[((node->flags + 4) >> 3) & 0x1F].y;
        for (; i <= o->ropeNodeCount; i++) {
            node = nextNode;
            if ((node->flags & (ROPE_NODE_WRAPPED | ROPE_NODE_PAIR)) != (ROPE_NODE_WRAPPED | ROPE_NODE_PAIR)) {
                /* segment from (x, y) by (dx, dy); start, end: its part of the length without tension */
                start = restLength * lengthBefore / length;
                end = restLength * (lengthBefore + node->length) / length;
                len = end - start;
                if (len <= 0) {
                    len = 1;
                }
                if (i != o->ropeNodeCount) {
                    dx = node[1].x - x;
                    dy = node[1].y - y;
                } else {
                    /* the last one goes to the tip of the rod */
                    if (o->flags & PLAYER_FACING_LEFT) {
                        dx = o->armX + kRodTipOffset[o->aimIndex].x - x;
                    } else {
                        dx = o->armX - kRodTipOffset[o->aimIndex].x - x;
                    }
                    dy = o->armY + kRodTipOffset[o->aimIndex].y - y;
                }
                nx = x;
                ny = y;
                pos = start;
                while (1) {
                    short ex, ey;

                    next = (pos | 0xF) + 1;
                    if (next > end) {
                        next = end;
                    }
                    ex = x + dx * (next - start) / len;
                    ey = y + dy * (next - start) / len;
                    line->x0 = PROJECT_X(nx);
                    line->y0 = PROJECT_Y(ny);
                    line->x1 = PROJECT_X(ex);
                    line->y1 = PROJECT_Y(ey);
                    if (pos & 0x10) {
                        setRGB0(line, 255, 230, 240);
                    } else {
                        setRGB0(line, 240, 100, 100);
                    }
                    AddPrim(&gOrderingTables[gDrawBufferIndex].ot[OT_LINE], line++);
                    if (--linesLeft <= 0 || next == end) {
                        break;
                    }
                    nx = ex;
                    ny = ey;
                    pos = next;
                }
            }
            if (linesLeft <= 0) {
                break;
            }
            lengthBefore += node->length;
            nextNode++;
            x = nextNode->x;
            y = nextNode->y;
        }
    } else {
        if (o->lostLureAngle & 0x8000) {
            sx = PROJECT_X(o->lostLureX >> 4);
            sy = PROJECT_Y(o->lostLureY >> 4);
            LureDraw(o, sx, sy, (o->lostLureAngle + 2) >> 2, (o->lostLureAngle - o->lostLureSpin * 2) >> 5,
                OT_LOST_LURE);
        }
    }
}

/* Breaks the line when the solver asked for it (ROPE_BREAK_WANTED). Returns 1 when it broke. */
int RopeCheckBreak(Player *o) {
    if (o->ropeState & ROPE_BREAK_WANTED) {
        o->ropeState = (o->ropeState & ~ROPE_BREAK_WANTED) | ROPE_BROKEN;
        SoundPlaySe(SE_LINE_BREAK);
        RopeDetachLure(o);
        return 1;
    }
    return 0;
}

/* Lets go of the wall or the object: the object is stunned for a while, the line is drawn in from now on. */
void RopeRelease(Player *o) {
    RopeReleaseInline(o);
}

/* The last solution before the line lets go: its length becomes the length without tension. */
void RopeSolveAndRelease(Player *o) {
    RopeSolveAndReleaseInline(o);
}

/* Lets the lure fall off with a small hop away from the player. Not called. */
void RopeDropLure(Player *o) {
    o->lostLureVx = (o->ropeNodes[0].x - o->ropeNodes[1].x >= 0) ? 0x18 : -0x18;
    o->lostLureVy = -0x40;
    o->lostLureX = o->ropeNodes[0].x << 4;
    o->lostLureY = o->ropeNodes[0].y << 4;
    o->lostLureAngle = (o->ropeNodes[0].flags & ROPE_NODE_ANGLE_MASK) | 0x8000;
    o->lostLureSpin = (o->lostLureVx < 0) ? 0x30 : -0x30;
}

void RopeInitMain(void) {
    RopeInit(&gPlayer);
}

void RopeUpdateMain(void) {
    PlayerUpdateRope(&gPlayer);
}
