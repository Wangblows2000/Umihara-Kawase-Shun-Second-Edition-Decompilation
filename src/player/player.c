/* Update of the player for one frame: door and death sequences, ledges, ladders, walking, jumping, pull of the
   line, collision with the map. */
#include "common.h"
#include "game/collision.h"
#include "game/input.h"
#include "game/map.h"
#include "game/object.h"
#include "game/player.h"
#include "game/sound.h"
#include "game/stage.h"
#include "game/util.h"

/* Defined here: reached through $gp */
u16 gPlayerInputHeld;
short gDoorAngle;
short gMapPixelHeight;
short gPlayerInputPressed;
short gDoorTiles[4];
u8 *gMapShapes;
u8 *gMapAttrs;
short gMapWidth;
short gDoorPixelX;
short gDoorPixelY;

/* do not match with the short parameters and result of the definitions */
#ifndef DREAMCAST /* the headers have the real types there */
short MathLength2D();
int MathAtan2();
#endif

/* Door sequence, PLAYER_DOOR_FRAMES long: the door opens, the player goes in, the door closes, the stage is
   cleared. */
void PlayerUpdateDoor(Player *o) {
    short t = o->doorTimer;

    if (t == 0x20) {
        SoundPlaySe(SE_DOOR_OPEN);
    }
    if (t == 0xB0) {
        SoundPlaySe(SE_DOOR_CLOSE);
    }
    if (o->doorTimer == PLAYER_DOOR_FRAMES) {
        o->bodyFrame = PLAYER_FRAME_NONE;
        gStageFlags = (gStageFlags & ~STAGE_FLAG_RUNNING) | STAGE_FLAG_CLEARED;
        return;
    }
    t = o->doorTimer >> 3;
    if (t >= 19) {
        t = 18;
    }
    gDoorAngle = kDoorAnglePhases[t];
    switch (gDoorAngle) {
    case -1: /* opens */
        gDoorAngle = (o->doorTimer - 0x28) * 0xF0 / 32;
        break;
    case -2: /* closes */
        gDoorAngle = 0xF0 - (o->doorTimer - 0x80) * 0xF0 / 64;
        if (gDoorAngle < 0) {
            gDoorAngle = 0;
        }
        break;
    }
    if (t >= 3) {
        o->flags |= PLAYER_FACING_LEFT;
    }
    o->bodyFrame = t + PLAYER_FRAME_DOOR;
    o->depthOffset = kDoorPlayerDepth[t];
    o->doorTimer++;
}

/* Death sequence. The first part (falling over or being crushed) lasts deathTimer frames; then the player flies
   away (DEATH_MODE_FLUTTER) and the stage ends: STAGE_FLAG_RUNNING is cleared. */
void PlayerUpdateDeath(Player *o) {
    int oldY = o->y;
    short x;
    short y;
    short i;
    short j;
    int hit;
    int inAir;

    switch (o->deathMode) {
    default: /* DEATH_MODE_FALL_OVER */
        if (--o->deathTimer == 0) {
            goto flutter;
        }
        if (o->flags & PLAYER_ON_GROUND) {
            o->vx = 0;
        }
        o->vy += PLAYER_GRAVITY;
        if (o->vy > PLAYER_MAX_FALL_SPEED) {
            o->vy = PLAYER_MAX_FALL_SPEED;
        }
        hit = CollideMove16x32(o);
        if (!(hit & HIT_STUCK)) {
            if (hit & HIT_FLOOR) {
                o->vy = 0x100;
                o->flags |= PLAYER_ON_GROUND;
            } else {
                o->flags &= ~PLAYER_ON_GROUND;
            }
            if (hit & HIT_CEILING) {
                o->vy = 0;
            }
            if (hit & HIT_WALLS) {
                o->vx = 0;
            }
            if ((o->y >> 8) >= gMapPixelHeight + PLAYER_BELOW_MAP) {
                o->y = (gMapPixelHeight + PLAYER_BELOW_MAP) << 8;
            }
            ObjectSplashAtWater(o, oldY, OBJ_TYPE_SPLASH_MEDIUM - OBJ_TYPE_SPLASH_FIRST);
        }
        o->pixelX = (o->x >> 8) - (o->flags & PLAYER_FACING_LEFT);
        o->pixelY = o->y >> 8;
        inAir = 0;
        if (!(o->flags & PLAYER_ON_GROUND)) {
            inAir = 1;
        }
        o->deathAnimTimer -= kDeathFrameSpeed[inAir][o->deathAnimStep];
        if (o->deathAnimTimer < 0) {
            o->deathAnimTimer = 0x80;
            o->deathAnimStep++;
        }
        o->bodyFrame = kDeathBodyFrames[inAir][o->deathAnimStep];
        break;
    case DEATH_MODE_CRUSHED:
        if (--o->deathTimer == 0) {
        flutter:
            o->deathMode = DEATH_MODE_FLUTTER;
            o->deathTimer = PLAYER_FLUTTER_FRAMES;
            o->flutterFlags = FLUTTER_FIRST | FLUTTER_DOWN;
            o->vy = -0x280;
            gStageFlags &= ~STAGE_FLAG_RUNNING;
            ObjectSpawnInPuff(o->x, o->y, 0);
            break;
        }
        /* free rows above (i) and below (j) the centre */
        x = o->x >> 8;
        y = o->y >> 8;
        for (i = 0; i < 16; i++) {
            if (MapIsRowBlocked16(x, y - i)) {
                break;
            }
        }
        for (j = 0; j < 16; j++) {
            if (MapIsRowBlocked16(x, y + j)) {
                break;
            }
        }
        if (j > 0) {
            o->y = (o->y & ~0xFF) + ((j - 16) << 8);
        } else if (i > 0) {
            o->y = (o->y & ~0xFF) + ((-16 - i) << 8);
        }
        if (o->crushHeight > i + j) {
            o->crushHeight = i + j;
        }
        if (o->crushHeight < 8) {
            o->deathTimer = 1;
        }
        o->bodyFrame = PLAYER_FRAME_CRUSHED;
        break;
    case DEATH_MODE_AT_ONCE:
        gStageFlags &= ~STAGE_FLAG_RUNNING;
        break;
    case DEATH_MODE_FLUTTER:
        if (--o->deathTimer == 0) {
            o->deathTimer = 1;
            o->flags &= ~PLAYER_ACTIVE;
            break;
        }
        /* zigzag: vy swings between 0 and 0xC0, vx follows it; he turns around whenever vy is back at 0 */
        if (o->flutterFlags & FLUTTER_DOWN) {
            o->vy += 0x20;
            if (o->vy >= 0xC0) {
                o->flutterFlags &= ~(FLUTTER_FIRST | FLUTTER_DOWN);
            }
        } else {
            o->vy -= 8;
            if (o->vy < 0) {
                o->flutterFlags |= FLUTTER_DOWN;
                o->flags ^= PLAYER_FACING_LEFT;
            }
        }
        if (o->flags & PLAYER_FACING_LEFT) {
            o->vx = o->vy + 0x80;
        } else {
            o->vx = -0x80 - o->vy;
        }
        o->x += o->vx;
        o->y += o->vy;
        if (o->flutterFlags & FLUTTER_DOWN) {
            i = 0;
        } else if (o->vy < 0x60) {
            i = 2;
        } else {
            i = 1;
        }
        if (!(o->flags & PLAYER_FACING_LEFT)) {
            i = 2 - i;
        }
        o->bodyFrame = i + PLAYER_FRAME_FLUTTER;
        break;
    }
}

/* Starts the death sequence unless the player is dying or in a door already: the body of PlayerStartDeath for the
   three ways to die that are found here. */
static inline void StartDeath(Player *o, int type) {
    do {
        if (!(o->flags & PLAYER_ACTIVE) || o->doorTimer || o->deathTimer) {
            break;
        }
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
    } while (0); /* the loop is needed for the match */
}

#define TILE_IS_LADDER_OR_DOOR(tile) \
    (gMapShapes[tile] == 0 && (gMapAttrs[tile] == MAP_MARK_LADDER || gMapAttrs[tile] == MAP_MARK_DOOR))

/* Update for one frame. A door or death sequence replaces everything else, then come the stun timers and one of
   three modes: on a ledge, on a ladder, or walking and flying. The last one ends with the pull of the line, the
   box move with its results (slopes, landing, ceiling, walls, grabbing a ledge) and the deadly places.
   Notes on the form, which the match needs:
    - Some locals (val, val2, n, m, tile, aux, speed, y) are used one after the other for unrelated values; with
      separate variables the registers differ. Comments tell what they hold.
    - The blocks left with break must be loops (do ... while (0)). */
void PlayerUpdate(Player *o) {
    BoxBody saved;
    int pad;
    int buttons;
    u16 oldInput;
    int oldY;
    short atLadder; /* 0x8000: UP or DOWN is held at a ladder or door that is not reached yet */
    short y;
    int val;
    int val2;
    short n;
    short m;
    short tile;
    short probeY;
    short aux;
    int speed;
    int beltSpeed;
    int slope;
    u16 oldFlags;
    u8 mark;

    /* input: val collects PLAYER_INPUT_* */
    pad = gPadHeld;
    buttons = (pad >> 12) & PLAYER_INPUT_DIRECTIONS;
    if (pad & PAD_CONFIRM) {
        buttons |= PLAYER_INPUT_CAST;
    }
    val = buttons;
    if (pad & PAD_CANCEL) {
        val |= PLAYER_INPUT_JUMP;
    }
    if (pad & (PAD_R1 | PAD_L1 | PAD_R2 | PAD_L2)) {
        if (pad & PAD_R1) {
            val |= PLAYER_INPUT_CAST_UP | PLAYER_INPUT_CAST_RIGHT;
        }
        if (pad & PAD_R2) {
            val |= PLAYER_INPUT_CAST_RIGHT | PLAYER_INPUT_CAST_DOWN;
        }
        if (pad & PAD_L1) {
            val |= PLAYER_INPUT_CAST_UP | PLAYER_INPUT_CAST_LEFT;
        }
        if (pad & PAD_L2) {
            val |= PLAYER_INPUT_CAST_DOWN | PLAYER_INPUT_CAST_LEFT;
        }
    }
    oldInput = o->inputHeld;
    oldY = o->y;
    gPlayerInputHeld = o->inputHeld = val;
    o->tumbleDirection = 0;
    o->depthOffset = 0;
    gPlayerInputPressed = o->inputPressed = val & ~oldInput;
    o->prevVx = o->vx;
    o->prevVy = o->vy;
    if (!(o->flags & PLAYER_ACTIVE)) {
        return;
    }
    atLadder = 0;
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
            o->hitCooldown = PLAYER_HIT_COOLDOWN;
        }
        gPlayerInputPressed = 0;
        gPlayerInputHeld = 0;
        if (--o->stunTimer == 0) {
            if (o->stunKind) {
                /* after the panic he is dazed for a while */
                o->stunKind = PLAYER_HIT_DAZE;
                o->stunTimer = 0x3C;
            } else {
                SoundPlaySe(SE_STUN_STOP);
                o->crouchTimer = 8;
            }
        }
    }
    if (o->hitCooldown) {
        o->hitCooldown--;
    }

    /* ---- hanging on a ledge or climbing it ---- */
    if (o->flags & PLAYER_ON_LEDGE) {
        do {
            u16 *tileMoveY;
            short handX;
            short handY;
            short nextY;
            short startY;

            if (o->stunTimer) {
                o->flags &= ~PLAYER_ON_LEDGE;
                break;
            }
            /* the hand must stay on the surface, which may move: n = climb phase, then tile, m = tries */
            o->flags &= ~PLAYER_ON_GROUND;
            n = o->ledgeTimer >> 3;
            if (o->flags & PLAYER_FACING_LEFT) {
                n += 6;
            }
            m = 3;
            tileMoveY = gTileAttrMoveY;
            handX = kLedgeHandOffset[n][0] + (o->x >> 8);
            handY = startY = kLedgeHandOffset[n][1] + (o->y >> 8);
            do {
                n = MapTestPoint(handX, handY);
                if (n == 0) {
                    break;
                }
                handY += tileMoveY[TILE_HIT_ATTR(n)];
            } while (--m);
            if (m == 0) {
                o->flags &= ~PLAYER_ON_LEDGE;
                break;
            }
            m = 3;
            do {
                nextY = handY + 1;
                n = MapTestPoint(handX, nextY);
                if (n) {
                    break;
                }
                handY = nextY;
            } while (--m);
            if (m == 0) {
                o->flags &= ~PLAYER_ON_LEDGE;
                break;
            }
            /* move with it; when something is in the way, let go. val, val2 = old position */
            o->floorAttr = TILE_HIT_ATTR(n);
            val = o->x;
            val2 = o->y;
            o->vx = 0;
            o->vy = (handY - startY) << 8;
            if (CollideMove16x32(o) & HIT_STUCK) {
                goto crushed;
            }
            if (val + o->vx != o->x || val2 + o->vy != o->y) {
                o->x = val;
                o->y = val2;
                o->vy = 0;
                o->vx = 0;
                if (CollideMove16x32(o) & HIT_STUCK) {
                    goto crushed;
                }
                o->flags &= ~PLAYER_ON_LEDGE;
                break;
            }
            o->vy = 0;
            o->vx = 0;
            /* climb: UP or toward the wall, down: DOWN or away from it. n = step of ledgeTimer, m = its old value */
            n = gPlayerInputHeld & PLAYER_INPUT_UP;
            if (gPlayerInputHeld & PLAYER_INPUT_DOWN) {
                n = -1;
            }
            if (gPlayerInputHeld & PLAYER_INPUT_LEFT) {
                n = (o->flags & PLAYER_FACING_LEFT) ? 1 : -1;
            }
            if (gPlayerInputHeld & PLAYER_INPUT_RIGHT) {
                n = (o->flags & PLAYER_FACING_LEFT) ? -1 : 1;
            }
            m = o->ledgeTimer;
            o->ledgeTimer += n;
            if ((o->ledgeTimer & 7) >= 5) {
                if (n >= 0) {
                    o->ledgeTimer = (o->ledgeTimer & ~7) + 8;
                } else {
                    o->ledgeTimer = (o->ledgeTimer & ~7) + 4;
                }
            }
            if ((o->ledgeTimer ^ m) & 0xFFF8) {
                /* next phase: n = 0 up, 1 down */
                if ((u16)o->ledgeTimer >= 0x30) {
                    o->flags &= ~PLAYER_ON_LEDGE;
                    break;
                }
                n = (u16)n >> 15;
                m = o->ledgeTimer >> 3;
                if (o->flags & PLAYER_FACING_LEFT) {
                    o->vx = -kLedgeClimbStep[n][m][0];
                } else {
                    o->vx = kLedgeClimbStep[n][m][0];
                }
                o->vy = kLedgeClimbStep[n][m][1];
            }
            val = o->x;
            val2 = o->y;
            if (CollideMove16x32(o) & HIT_STUCK) {
                goto crushed;
            }
            if (val + o->vx != o->x || val2 + o->vy != o->y) {
                o->x = val;
                o->y = val2;
                o->vy = 0;
                o->vx = 0;
                if (CollideMove16x32(o) & HIT_STUCK) {
                    goto crushed;
                }
                o->flags &= ~PLAYER_ON_LEDGE;
                break;
            }
            o->vy = 0;
            o->vx = 0;
            o->bodyFrame = (o->ledgeTimer >> 3) + PLAYER_FRAME_LEDGE;
        } while (0);
        if (!(o->flags & PLAYER_ON_LEDGE)) {
            /* HIT_SLOPE_LEFT_STEEP is not cleared here */
            o->flags &= ~(PLAYER_ON_LEDGE | HIT_SLOPE_LEFT | HIT_SLOPE_RIGHT_STEEP | HIT_SLOPE_RIGHT |
                          PLAYER_WALKING | PLAYER_ON_GROUND);
            o->walkDelay = 0;
            if (o->ledgeTimer >= 0) {
                o->flags |= PLAYER_ON_GROUND;
            }
            o->animTimer = o->crouchTimer = o->ledgeTimer = 8;
        }
        goto moved;
    }
    if (o->ledgeTimer) {
        o->ledgeTimer--;
    }

    /* ---- UP or DOWN at a ladder or a door ---- */
    if (!(o->flags & PLAYER_ON_LADDER)) {
        do {
            if ((gPlayerInputHeld & (PLAYER_INPUT_UP | PLAYER_INPUT_DOWN)) &&
                (o->ropeState & (ROPE_OUT | ROPE_HOOKED | ROPE_FLYING)) < (ROPE_OUT | ROPE_FLYING) &&
                o->catchProgress == 0) {
                if (gPlayerInputHeld & PLAYER_INPUT_UP) {
                    probeY = o->pixelY;
                } else {
                    probeY = o->pixelY + 8;
                }
                if (probeY >= 0 && probeY < gMapPixelHeight) {
                    /* the marks stand in pairs: this tile or the one to the left; aux = x of the pair */
                    aux = o->pixelX;
                    tile = gMapWidth * (probeY >> 3) + (aux >> 3);
                    if (!TILE_IS_LADDER_OR_DOOR(tile)) {
                        tile--;
                        aux -= 8;
                        if (!TILE_IS_LADDER_OR_DOOR(tile)) {
                            break;
                        }
                    }
                    mark = gMapAttrs[tile];
                    if (mark == MAP_MARK_DOOR &&
                        (!(gPlayerInputHeld & PLAYER_INPUT_UP) || !(o->flags & PLAYER_ON_GROUND))) {
                        break;
                    }
                    /* walk to its middle first. val, val2 = distance before the last and after the next step */
                    aux = (aux & ~7) + 8;
                    val = (aux << 8) - (o->x - o->vx);
                    oldFlags = o->flags;
                    atLadder |= 0x8000;
                    if (oldFlags & PLAYER_ON_GROUND) {
                        if (o->pixelX < aux) {
                            o->flags = oldFlags & ~PLAYER_FACING_LEFT;
                            o->vx = 0x100;
                        } else {
                            o->flags = oldFlags | PLAYER_FACING_LEFT;
                            o->vx = -0x100;
                        }
                    }
                    val2 = (aux << 8) - (o->x + o->vx);
                    if ((val2 < -0x100 || val2 > 0x100) && (val ^ val2) >= 0) {
                        break;
                    }
                    o->flags = oldFlags;
                    o->x = aux << 8;
                    o->vy = 0;
                    o->vx = 0;
                    if (mark == MAP_MARK_LADDER) {
                        o->y |= 0xFF;
                        /* 0x4000 is never set */
                        o->flags = (o->flags & (PLAYER_ACTIVE | 0x4000 | PLAYER_FACING_LEFT)) | PLAYER_ON_LADDER;
                        /* ends at once, because tile is an open ladder tile here: n stays 0 */
                        n = 0;
                        while (gMapShapes[tile] != 0 || gMapAttrs[tile] == MAP_MARK_DOOR) {
                            tile -= gMapWidth;
                            if (tile < 0) {
                                break;
                            }
                            n++;
                        }
                        if (n & 1) {
                            o->flags |= PLAYER_LADDER_ODD;
                        }
                    } else {
                        MapCell *cells;
                        short doorX;
                        short doorY;

                        o->y = probeY << 8;
                        o->floorAttr = 0;
                        o->doorTimer = 1;
                        o->x += 4 << 8;
                        for (n = 3; n > 0; n--) {
                            if (gDoorTiles[n] == tile) {
                                break;
                            }
                        }
                        doorX = aux - 24;
                        doorY = probeY - 32;
                        gDoorPixelX = doorX;
                        gDoorPixelY = doorY;
                        o->exitIndex = n;
                        gDoorAngle = 0;
                        gStageFlags |= STAGE_FLAG_CLOCK_STOPPED;
                        o->pixelX = (o->x >> 8) - (o->flags & PLAYER_FACING_LEFT);
                        o->pixelY = o->y >> 8;
                        o->ropeState |= ROPE_NO_REHOOK | ROPE_LET_GO;
                        cells = &gMapBackCells[(doorX >> 4) + 2 + ((doorY >> 4) + 1) * gMapBackWidth];
                        DOOR_ROW_OPEN(cells);
                        cells += gMapBackWidth;
                        DOOR_ROW_OPEN(cells);
                        cells += gMapBackWidth;
                        DOOR_ROW_OPEN(cells);
                        PlayerUpdateDoor(o);
                        return;
                    }
                }
            }
        } while (0);
    }

    /* ---- on a ladder ---- */
    if (o->flags & PLAYER_ON_LADDER) {
        if (o->stunTimer == 0) {
            do {
                short nextY;

                n = gPlayerInputHeld & PLAYER_INPUT_DIRECTIONS;
                o->vx = 0;
                if (n == PLAYER_INPUT_LEFT || n == PLAYER_INPUT_RIGHT) {
                    if (!(o->flags & PLAYER_AT_LADDER_TOP)) {
                        break;
                    }
                    n = PLAYER_INPUT_UP;
                }
                /* y = climb step, val = distance to the point that must still be on the ladder */
                do {
                    y = (n << 6) & 0x100; /* PLAYER_INPUT_DOWN */
                    val = 8 << 8;
                    if (n & PLAYER_INPUT_UP) {
                        y = -0x100;
                        val = -0x100;
                    }
                    if (y == 0) {
                        break;
                    }
                    if ((o->ropeState & ROPE_OUT) &&
                        MapTestPoint((o->x >> 8) - (o->flags & PLAYER_FACING_LEFT), (o->y + y) >> 8)) {
                        y = 0;
                    }
                    o->y += y;
                } while (0);
                nextY = (o->y + val) >> 8;
                if ((u16)nextY < (u16)gMapPixelHeight) {
                    tile = (o->x >> 11) + gMapWidth * (nextY >> 3) - 1;
                    if (gMapShapes[tile] != 0 || gMapAttrs[tile] == MAP_MARK_LADDER) {
                        goto climbed;
                    }
                }
            } while (0);
        }
        PlayerLeaveLadder(o, oldY);
    climbed:
        if (o->flags & PLAYER_ON_LADDER) {
            /* look for the upper end near the feet: m = row, n = tile, tile = rows left to test */
            m = ((o->y >> 8) + 16) >> 3;
            o->flags &= ~PLAYER_AT_LADDER_TOP;
            n = (o->x >> 11) + m * gMapWidth - 1;
            o->bodyFrame = ((o->y >> 8) % 20) * 8 / 20 + PLAYER_FRAME_LADDER;
            for (tile = 2; tile > 0; tile--) {
                if ((gMapShapes[n] | gMapShapes[n + 1]) &&
                    !(gMapShapes[n - gMapWidth] | gMapShapes[n - gMapWidth + 1])) {
                    break;
                }
                n -= gMapWidth;
            }
            if (tile) {
                short distance;

                distance = (m + tile - 2) * 8 - (o->y >> 8);
                if ((u16)distance < 16) {
                    o->bodyFrame = kLadderTopFrames[distance];
                    o->flags |= PLAYER_AT_LADDER_TOP;
                }
            }
        }
        if ((o->y >> 8) >= gMapPixelHeight + PLAYER_BELOW_MAP) {
            StartDeath(o, DEATH_BY_FALL);
        }
        goto moved;
    }

    /* ---- walking ---- */
    if (o->flags & PLAYER_ON_GROUND) {
        n = o->flags & PLAYER_SLOPE_STEEP;
        if (n) {
            /* slides down, m = acceleration */
            m = (o->slopeSlideBoost >> 2) + 8;
            if (n == HIT_SLOPE_RIGHT_STEEP && o->vx < 0x140) {
                o->vx += m;
            }
            if (n == HIT_SLOPE_LEFT_STEEP && o->vx > -0x140) {
                o->vx -= m;
            }
            o->vy += 9;
            if (o->vy > PLAYER_MAX_FALL_SPEED) {
                o->vy = PLAYER_MAX_FALL_SPEED;
            }
        } else {
            o->vy += PLAYER_GRAVITY;
            if (o->vy > PLAYER_MAX_FALL_SPEED) {
                o->vy = PLAYER_MAX_FALL_SPEED;
            }
        }
        if ((gPlayerInputHeld & PLAYER_INPUT_DIRECTIONS) == PLAYER_INPUT_DOWN) {
            if (o->crouchTimer < 4) {
                o->crouchTimer++;
            }
        } else if (o->crouchTimer) {
            o->crouchTimer--;
        }
        /* speed = acceleration by walking, val = friction */
        speed = 0x46;
        beltSpeed = gTileAttrBeltSpeed[o->floorAttr];
        val = 0x24;
        if (gTileAttrFlags[o->floorAttr] & TILE_ATTR_SLIPPERY) {
            if (o->flags & PLAYER_SLOPE_MASK) {
                val2 = o->vx + kSlideAccel[(o->flags & PLAYER_SLOPE_MASK) >> 8];
                if (val2 >= -0x400 && val2 <= 0x400) {
                    o->vx = val2;
                }
            }
            val = 4;
            speed = 0x10;
        } else if (o->flags & PLAYER_SLOPE_STEEP) {
            val = 0xC;
            speed = 0x10;
        }
        if (o->crouchTimer) {
            val <<= 1;
        } else if (o->catchProgress) {
            val += val >> 1;
        }
        o->vx -= beltSpeed;
        if (o->vx > 0) {
            o->vx -= val;
            if (o->vx < 0) {
                o->vx = 0;
            }
        } else {
            o->vx += val;
            if (o->vx > 0) {
                o->vx = 0;
            }
        }
        aux = o->vx * 3 / 16; /* speed of the walk animation */
        if (aux < 0) {
            aux = -aux;
        }
        if (gPlayerInputHeld & (PLAYER_INPUT_UP | PLAYER_INPUT_DOWN)) {
            if (o->walkDelay) {
                speed = 0;
            }
        } else if (!(gPlayerInputHeld & (PLAYER_INPUT_LEFT | PLAYER_INPUT_RIGHT))) {
            o->walkDelay = 8;
        } else if (o->walkDelay) {
            o->walkDelay--;
        }
        if (!(atLadder & 0x8000)) {
            if ((gPlayerInputHeld & PLAYER_INPUT_LEFT) && speed) {
                aux = 0x40;
                if (o->vx > -PLAYER_RUN_SPEED) {
                    int steep;

                    steep = o->flags & PLAYER_SLOPE_STEEP;
                    if (steep) {
                        if (steep == HIT_SLOPE_RIGHT_STEEP) {
                            o->vy -= speed;
                        }
                        if (steep == HIT_SLOPE_LEFT_STEEP) {
                            o->vy += speed;
                        }
                        o->vx -= speed;
                        if (o->vx < -PLAYER_RUN_SPEED) {
                            o->vx = -PLAYER_RUN_SPEED;
                        }
                        if (++o->slopeSlideBoost < 0x80) {
                            o->slopeSlideBoost = 0x80;
                        }
                    } else {
                        o->vx -= speed;
                        if (o->vx < -PLAYER_RUN_SPEED) {
                            o->vx = -PLAYER_RUN_SPEED;
                        }
                    }
                }
                if (!(o->flags & PLAYER_FACING_LEFT) && !o->catchProgress) {
                    if (o->aimIndex < PLAYER_AIM_LADDER) {
                        o->aimIndex = (0x10 - o->aimIndex) & 0x1F;
                    }
                    o->flags |= PLAYER_FACING_LEFT;
                }
            }
            if ((gPlayerInputHeld & PLAYER_INPUT_RIGHT) && speed) {
                aux = 0x40;
                if (o->vx < PLAYER_RUN_SPEED) {
                    int steep;

                    steep = o->flags & PLAYER_SLOPE_STEEP;
                    if (steep) {
                        if (steep == HIT_SLOPE_RIGHT_STEEP) {
                            o->vy += speed;
                        }
                        if (steep == HIT_SLOPE_LEFT_STEEP) {
                            o->vy -= speed;
                        }
                        o->vx += speed;
                        if (o->vx > PLAYER_RUN_SPEED) {
                            o->vx = PLAYER_RUN_SPEED;
                        }
                        if (++o->slopeSlideBoost < 0x80) {
                            o->slopeSlideBoost = 0x80;
                        }
                    } else {
                        o->vx += speed;
                        if (o->vx > PLAYER_RUN_SPEED) {
                            o->vx = PLAYER_RUN_SPEED;
                        }
                    }
                }
                if ((o->flags & PLAYER_FACING_LEFT) && !o->catchProgress) {
                    if (o->aimIndex < PLAYER_AIM_LADDER) {
                        o->aimIndex = (0x10 - o->aimIndex) & 0x1F;
                    }
                    o->flags &= ~PLAYER_FACING_LEFT;
                }
            }
        }
        if (gPlayerInputHeld & (PLAYER_INPUT_LEFT | PLAYER_INPUT_RIGHT)) {
            o->slopeSlideBoost -= 8;
            if (o->slopeSlideBoost < 0) {
                o->slopeSlideBoost = 0;
            }
        }
        if (o->stunTimer && o->stunKind) {
            /* panic: runs forward in jerks */
            if (o->stunTimer & 7) {
                o->vx = (o->flags & PLAYER_FACING_LEFT) ? -0x40 : 0x40;
            } else {
                o->vx = (o->flags & PLAYER_FACING_LEFT) ? -0x200 : 0x200;
            }
        }
        val2 = o->vx; /* without the belt */
        o->airSpeedLimit = o->vx = val2 + beltSpeed;
        if (o->airSpeedLimit < 0) {
            o->airSpeedLimit = -o->airSpeedLimit;
        }
        if (o->airSpeedLimit < 0x80) {
            o->airSpeedLimit = 0x80;
        }
        if (o->airSpeedLimit > PLAYER_RUN_SPEED) {
            o->airSpeedLimit = PLAYER_RUN_SPEED;
        }
        if (val2 == 0 && (speed == 0 || !(gPlayerInputHeld & (PLAYER_INPUT_LEFT | PLAYER_INPUT_RIGHT)))) {
            o->flags &= ~PLAYER_WALKING;
            if (o->castTimer & 0x1F) {
                /* n = direction of the cast, so that bit 2 means backward or up */
                if (o->flags & PLAYER_FACING_LEFT) {
                    n = 5 - o->ropeState;
                } else {
                    n = o->ropeState + 1;
                }
                if (n & 4) {
                    o->bodyFrame = (o->castTimer >> 2) + PLAYER_FRAME_CAST_BACK;
                } else {
                    o->bodyFrame = (o->castTimer >> 2) + PLAYER_FRAME_CAST;
                }
            } else {
                o->bodyFrame = PLAYER_FRAME_STAND;
            }
        } else {
            o->flags |= PLAYER_WALKING;
            o->animTimer = (o->animTimer + aux) & 0x7FF;
            o->bodyFrame = o->animTimer >> 8;
        }
        if (o->crouchTimer) {
            if (o->crouchTimer < 4) {
                o->bodyFrame = PLAYER_FRAME_CROUCH_HALF;
            } else {
                o->bodyFrame = PLAYER_FRAME_CROUCH;
            }
        }
        if (gPlayerInputPressed & PLAYER_INPUT_JUMP) {
            /* from a slope part of the speed along it is kept: speed = vy before, val = vy from the slope */
            speed = o->vy;
            o->slopeStickTimer = 0;
            o->vy = -PLAYER_JUMP_SPEED;
            slope = o->flags & PLAYER_SLOPE_STEEP;
            if (slope) {
                if (slope == HIT_SLOPE_RIGHT_STEEP) {
                    val = (o->vx + speed * 2) * 2 / 5;
                    o->vx = val / 2 + 0x1CA;
                    o->vy = val - 0x394;
                }
                if (slope == HIT_SLOPE_LEFT_STEEP) {
                    val = (o->vx - speed * 2) * 2 / 5;
                    o->vx = val / 2 - 0x1CA;
                    o->vy = -val - 0x394;
                }
            }
            if (gTileAttrFlags[o->floorAttr] & TILE_ATTR_SLIPPERY) {
                n = o->flags & PLAYER_SLOPE_GENTLE;
                if (n) {
                    if (n == HIT_SLOPE_RIGHT) {
                        if (o->vx >= -0x200 && o->vx <= 0x200) {
                            o->vx = (o->vx * 4 + speed * 2) / 5 + 0xC0;
                        }
                    }
                    if (n == HIT_SLOPE_LEFT) {
                        if (o->vx >= -0x200 && o->vx <= 0x200) {
                            o->vx = (o->vx * 4 - speed * 2) / 5 - 0xC0;
                        }
                    }
                }
            }
            o->animTimer = 0;
            if ((atLadder & 0x8000) && !(gPlayerInputHeld & (PLAYER_INPUT_LEFT | PLAYER_INPUT_RIGHT))) {
                o->vx = 0;
            }
        }
    } else {
        /* ---- in the air ---- */
        o->vy += PLAYER_GRAVITY;
        if (o->vy > PLAYER_MAX_FALL_SPEED) {
            o->vy = PLAYER_MAX_FALL_SPEED;
        }
        if (o->animTimer < 15) {
            if (++o->animTimer == 15) {
                o->airSpeedLimit = PLAYER_RUN_SPEED;
            }
        }
        if (o->vx > 0) {
            o->vx--;
        }
        if (o->vx < 0) {
            o->vx++;
        }
        if (gPlayerInputHeld & PLAYER_INPUT_LEFT) {
            if (-o->airSpeedLimit < o->vx) {
                o->vx -= 0x10;
                if (o->vx < -o->airSpeedLimit) {
                    o->vx = -o->airSpeedLimit;
                }
            }
        }
        if (gPlayerInputHeld & PLAYER_INPUT_RIGHT) {
            if (o->vx < o->airSpeedLimit) {
                o->vx += 0x10;
                if (o->airSpeedLimit < o->vx) {
                    o->vx = o->airSpeedLimit;
                }
            }
        }
        o->bodyFrame = (o->animTimer >> 2) + PLAYER_FRAME_JUMP;
        if (o->animTimer >= 15 && MathLength2D(o->vx, o->vy) >= 0x240) {
            int quarter;

            if (o->flags & PLAYER_FACING_LEFT) {
                n = MathAtan2(o->vx, o->vy);
            } else {
                n = MathAtan2(-o->vx, o->vy);
            }
            quarter = ((n + 0x280) & 0x300) >> 8;
            o->tumbleDirection = quarter + 1;
            o->bodyFrame = quarter + PLAYER_FRAME_TUMBLE;
        }
    }

    /* ---- pull of the stretched line: n = strength, m = direction ---- */
    if ((o->ropeState & (ROPE_OUT | ROPE_HOOKED)) == (ROPE_OUT | ROPE_HOOKED)) {
        n = o->ropeLength - o->ropeRestLength;
        if (n > 0) {
            short dx;
            RopeNode *node;

            if ((o->hookTarget & 0xF000) == ROPE_TARGET_OBJECT) {
                n = ((n * ((o->hookPullScale + 8) >> 4) >> 7) + n) >> 1;
            }
            node = &o->ropeNodes[o->ropeNodeCount];
            dx = node[0].x - node[1].x;
            m = MathAtan2(dx, node[0].y - node[1].y);
            if ((o->flags & (PLAYER_WALKING | PLAYER_ON_GROUND)) == (PLAYER_WALKING | PLAYER_ON_GROUND)) {
                /* walking against the pull */
                if ((dx > 0 && (gPlayerInputHeld & PLAYER_INPUT_LEFT)) ||
                    (dx < 0 && (gPlayerInputHeld & PLAYER_INPUT_RIGHT))) {
                    n = n / 4 + n / 8;
                }
            }
            if (n >= 32) {
                n = 32;
            }
            o->ropePullX = (kSinTable[m] * (n * 6 / 4) + 0x40) / 128;
            o->vx += o->ropePullX;
            o->ropePullY = (kSinTable[(m - ANGLE_QUARTER) & ANGLE_MASK] * (n * 5 / 4) + 0x40) / 128;
            o->vy += o->ropePullY;
        }
    }

    /* ---- limits of the speed ---- */
    if (o->flags & PLAYER_ON_GROUND) {
        /* downward speed that keeps him on the floor; the unsigned compares leave out vy < 0 */
        if (o->flags & PLAYER_SLOPE_STEEP) {
            if ((u16)o->vy < 0x280) {
                o->vy = o->vy * 2 + 0x180;
                if (o->vy > 0x280) {
                    o->vy = 0x280;
                }
            }
        } else if (o->flags & PLAYER_SLOPE_GENTLE) {
            int minVy;

            val = o->vx;
            if (val < 0) {
                val = -val;
            }
            minVy = (val >> 1) + 0x140;
            if ((u32)o->vy < (u32)minVy) {
                o->vy = minVy;
            }
        } else if ((u16)o->vy < 0x140) {
            o->vy = 0x140;
        }
    }
    if (o->flags & PLAYER_SLOPE_STEEP) {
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
    if (o->vy > PLAYER_MAX_FALL_SPEED) {
        o->vy = PLAYER_MAX_FALL_SPEED;
    }
    if (o->flags & (PLAYER_PUSH_LEFT | PLAYER_PUSH_RIGHT)) {
        if (o->flags & PLAYER_PUSH_LEFT) {
            if (o->vx >= -0x100) {
                o->vx -= 0x40;
                if (o->vx < -0x100) {
                    o->vx = -0x100;
                }
            }
        }
        if (o->flags & PLAYER_PUSH_RIGHT) {
            if (o->vx <= 0x100) {
                o->vx += 0x40;
                if (o->vx > 0x100) {
                    o->vx = 0x100;
                }
            }
        }
    }

    /* ---- move; val = result, n = the same with corrections ---- */
    saved = *(BoxBody *)o; /* .flags is used after the move */
    val = CollideMove16x32(o);
    o->floorAttr = HIT_FLOOR_ATTR(val);
    n = val;
    if (val & HIT_STUCK) {
    crushed:
        StartDeath(o, DEATH_BY_CRUSH);
        return;
    }
    o->flags &= ~(PLAYER_SLOPE_MASK | PLAYER_PUSH_LEFT | PLAYER_PUSH_RIGHT);
    switch (val & HIT_SLOPE_MASK) {
    case HIT_SLOPE_RIGHT_STEEP:
        if (o->vx * 4 - o->vy * 2 <= 0) {
            o->slopeStickTimer = 3;
            o->slopeStickBits = val & HIT_SLOPE_MASK;
        } else {
            n = val & ~HIT_FLOOR; /* moves away from the slope */
        }
        break;
    case HIT_SLOPE_LEFT_STEEP:
        if (o->vx * 4 + o->vy * 2 >= 0) {
            o->slopeStickTimer = 3;
            o->slopeStickBits = val & HIT_SLOPE_MASK;
        } else {
            n = val & ~HIT_FLOOR;
        }
        break;
    default:
        if (o->vy >= 0) {
            o->slopeStickTimer = 0;
        } else {
            n &= ~HIT_FLOOR;
        }
        break;
    }
    if (o->slopeStickTimer) {
        o->slopeStickTimer--;
        if (!(n & HIT_FLOOR)) {
            n = (n & ~HIT_SLOPE_MASK) | HIT_FLOOR | o->slopeStickBits;
        }
    }
    if (n & HIT_FLOOR) {
        if ((saved.flags & (PLAYER_SLOPE_STEEP | PLAYER_ON_GROUND)) == PLAYER_ON_GROUND && (n & PLAYER_SLOPE_STEEP)) {
            o->vx /= 2;
        }
        o->flags |= n & HIT_SLOPE_MASK;
        speed = o->vy;
        o->vy = PLAYER_GRAVITY;
        if (!(o->flags & PLAYER_ON_GROUND)) {
            /* landing: on a slope turn the speed along it. speed = vy before, val = speed along the slope */
            slope = n & PLAYER_SLOPE_STEEP;
            if (slope) {
                if (slope == HIT_SLOPE_RIGHT_STEEP) {
                    val = (o->vx + speed * 2) * 2 / 5;
                    o->vx = val / 2;
                    o->vy = val + 0x100;
                }
                if (slope == HIT_SLOPE_LEFT_STEEP) {
                    val = (o->vx - speed * 2) * 2 / 5;
                    o->vx = val / 2;
                    o->vy = -val + 0x100;
                }
            }
            if (gTileAttrFlags[o->floorAttr] & TILE_ATTR_SLIPPERY) {
                slope = o->flags & PLAYER_SLOPE_GENTLE;
                if (slope) {
                    if (slope == HIT_SLOPE_RIGHT) {
                        val = (o->vx * 4 + speed * 2) / 5;
                        o->vx = val;
                        o->vy = val / 2 + 0x100;
                    }
                    if (slope == HIT_SLOPE_LEFT) {
                        val = (o->vx * 4 - speed * 2) / 5;
                        o->vx = val;
                        o->vy = -val / 2 + 0x100;
                    }
                }
            }
            if ((gPlayerInputHeld & PLAYER_INPUT_DIRECTIONS) == PLAYER_INPUT_DOWN) {
                o->crouchTimer = 4;
                o->bodyFrame = PLAYER_FRAME_CROUCH_HALF;
            } else {
                o->crouchTimer = 0;
                o->bodyFrame = PLAYER_FRAME_STAND;
            }
            o->crouchPull = 0;
            if (o->stunTimer && !o->stunKind) {
                /* dazed: bounces, less and less */
                val = (o->stunTimer << 3) + 0x100;
                if (val >= 0x200) {
                    if (val > 0x400) {
                        val = 0x400;
                    }
                    o->vy = -val;
                }
            }
        }
        o->flags |= PLAYER_ON_GROUND;
        if (o->crouchTimer) {
            /* the line pulls up a crouching player: he resists with a downward speed of 0x77, which falls to 0x48
               as the pull adds up */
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
        o->flags &= ~PLAYER_ON_GROUND;
        if (saved.flags & PLAYER_ON_GROUND) {
            o->animTimer = 0;
            o->bodyFrame = PLAYER_FRAME_JUMP;
            if (o->stunTimer && o->stunKind) {
                o->vx = (o->flags & PLAYER_FACING_LEFT) ? -0x80 : 0x80;
            }
        }
    }
    if ((n & HIT_CEILING) && o->vy < 0) {
        o->vy = 0;
        o->flags |= n & (HIT_CEILING_SLOPE_LEFT | HIT_CEILING_SLOPE_RIGHT);
    }
    if (n & HIT_WALLS) {
        if (o->stunTimer && o->stunKind) {
            /* panic: turns around */
            if (n & HIT_WALL_RIGHT) {
                o->flags |= PLAYER_FACING_LEFT;
            }
            if (n & HIT_WALL_LEFT) {
                o->flags &= ~PLAYER_FACING_LEFT;
            }
            o->vx = 0;
        } else {
            o->vx = 0;
            if (o->vy >= 0 && !(n & HIT_FLOOR) && !(gPlayerInputHeld & PLAYER_INPUT_DOWN) && !o->catchProgress &&
                !o->ledgeTimer) {
                /* falling along the wall: hold on to its upper edge. m = far column of the tile, 7 (wall on the
                   right) or 0; tile = shape and attribute, y = row, val2 and val = new position */
                do {
                    short wallRight;
                    short wallX;
                    int centerY;

                    wallRight = n & HIT_WALL_RIGHT;
                    if (wallRight && !(gPlayerInputHeld & PLAYER_INPUT_RIGHT)) {
                        break;
                    }
                    if ((n & HIT_WALL_LEFT) && !(gPlayerInputHeld & PLAYER_INPUT_LEFT)) {
                        break;
                    }
                    m = wallRight ? 7 : 0;
                    if (m) {
                        wallX = (o->x + 0xA00) >> 8;
                    } else {
                        wallX = (o->x - 0xA01) >> 8;
                    }
                    centerY = o->y >> 8;
                    y = centerY;
                    if (MapTestPoint(wallX, centerY - 8)) {
                        break;
                    }
                    tile = MapTestPoint(wallX, centerY);
                    if (tile == 0) {
                        break;
                    }
                    if (kTileColumnMasks[TILE_HIT_SHAPE(tile)][m] & 1) {
                        y = (centerY & ~7) - 1;
                        tile = MapTestPoint(wallX, y);
                    }
                    if (m) {
                        val2 = ((wallX & 0xFFF8) << 8) - 0x800;
                    } else {
                        val2 = ((wallX & 0xFFF8) << 8) + 0x1001;
                    }
                    val = ((y & 0xFFF8) + kLedgeHangOffsetY[m & 1][TILE_HIT_SHAPE(tile)]) << 8;
                    if (MapIsBoxBlocked16x32(val2 >> 8, val >> 8)) {
                        break;
                    }
                    if (MapIsBoxBlocked16x32(m ? (val2 >> 8) + 1 : (val2 >> 8) - 1, (val >> 8) - 22)) {
                        break;
                    }
                    o->x = val2;
                    o->y = val;
                    o->ledgeTimer = 0;
                    o->flags = (o->flags | PLAYER_ON_LEDGE | PLAYER_FACING_LEFT) ^ (m & 1);
                } while (0);
            }
        }
    }
    if (o->stunTimer) {
        if (o->stunKind) {
            o->bodyFrame = ((o->stunTimer >> 3) & 3) + PLAYER_FRAME_PANIC;
        } else if ((o->flags & (PLAYER_WALKING | PLAYER_ON_GROUND)) == PLAYER_ON_GROUND) {
            o->bodyFrame = PLAYER_FRAME_DAZED_FLOOR;
        } else {
            o->bodyFrame = (o->vy < 0) ? PLAYER_FRAME_DAZED_UP : PLAYER_FRAME_DAZED_DOWN;
        }
    }

    /* ---- deadly places ---- */
    if ((o->y >> 8) >= gMapPixelHeight + PLAYER_BELOW_MAP) {
        StartDeath(o, DEATH_BY_FALL);
        return;
    }
    if (gTileAttrFlags[o->floorAttr] & TILE_ATTR_SPIKES) {
        /* only when he does not come from below */
        if (o->prevVy >= 0) {
            StartDeath(o, DEATH_BY_ENEMY);
        }
    }
moved:
    ObjectSplashAtWater(o, oldY, OBJ_TYPE_SPLASH_MEDIUM - OBJ_TYPE_SPLASH_FIRST);
    o->pixelX = (o->x >> 8) - (o->flags & PLAYER_FACING_LEFT);
    o->pixelY = o->y >> 8;
}
