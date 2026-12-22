/* Enemies: contact callbacks and the update and draw callbacks of fish, snails and
   birds; also splashes, the puff of smoke and the backpack. */
#include "common.h"
#include "game/collision.h"
#include "game/enemy.h"
#include "game/gimmick.h"
#include "game/main.h"
#include "game/map.h"
#include "game/object.h"
#include "game/player.h"
#include "game/sound.h"
#include "game/sprite.h"
#include "game/stage.h"
#include "game/util.h"

/* Some reads of Object.state and Object.flags keep a cast to short or u_short that changes
   no value here: it selects the load instruction of the original. */

/* Defined here: reached through $gp */
short gMapPixelWidth;
short gMapPixelHeight;
u8 *gMapShapes;
short gDrawBufferIndex;
short gMapWidth;
short gMapHeight;
short gPerchPointCount;
short kSnailSlopeMasks[4];

/* Gravity and the speed limit with it */
#define APPLY_GRAVITY(o)                  \
    (o)->vy += OBJECT_GRAVITY;            \
    if ((o)->vy > OBJECT_MAX_SPEED) {     \
        (o)->vy = OBJECT_MAX_SPEED;       \
    }

extern short gPlayerCatchProgress;

short ObjectRandom(void);
#ifndef DREAMCAST /* the headers have the real types there */
void SpriteDrawShaded(void *ot, short x, short y, int shade, SpriteDef *sprite);
#endif

/* Sets `side` to PLAYER_HIT_FROM_LEFT or 0: from where the object runs into the player */
#define GET_HIT_SIDE(side, speed, o, player)                                 \
    speed = (o)->vx - (player)->vx;                                          \
    if (speed == 0) {                                                        \
        side = ((o)->flags & OBJ_FACING_LEFT) ? 0 : PLAYER_HIT_FROM_LEFT;    \
    } else {                                                                 \
        side = (speed < 0) ? 0 : PLAYER_HIT_FROM_LEFT;                       \
    }

/* touchPlayer: knocks the player back; the object ends in a puff (a copy of ObjectKill). */
void ObjectHitPlayerAndVanish(Object *o, Player *player) {
    int speed;
    short side;
    short target;

    GET_HIT_SIDE(side, speed, o, player);
    PlayerKnockOut(player, side, 0x1C0);
    EnemyLoadRemove(o);
    o->type = OBJ_TYPE_PUFF;
    o->def = &gObjectDefPuff;
    o->flags = OBJ_ACTIVE | OBJ_NO_TOUCH | OBJ_NO_HOOK;
    o->animFrame = 0;
    o->work32 = 0;
    o->work30 = 0;
    target = gPlayer.hookTarget;
    if ((target & 0xF000) == ROPE_TARGET_OBJECT && o == &gObjects[target]) {
        gPlayer.ropeState &= ~(ROPE_HOOKED | ROPE_FLYING);
    }
    if (o->hookState != 0) {
        o->hookState = 0;
        SoundPlaySe(SE_STUN_STOP);
    }
}

/* Knocks the player back; the object stays. Not used. */
void ObjectHitPlayer(Object *o, Player *player) {
    int speed;
    short side;

    GET_HIT_SIDE(side, speed, o, player);
    PlayerKnockOut(player, side, 0x1C0);
}

/* touchPlayer: throws the player over and turns him (PLAYER_HIT_PANIC); the object stays. */
void ObjectHitPlayerAndTurn(Object *o, Player *player) {
    int speed;
    short side;

    GET_HIT_SIDE(side, speed, o, player);
    PlayerKnockOut(player, side | PLAYER_HIT_PANIC, 0x1C0);
}

/* A splash is drawn at the water surface, whose front edge has the scale 72/64. */
void SplashDraw(Object *o) {
    SpriteDef *sprites;
    int x, y;

    sprites = &gSpriteDefs[o->def->spriteBase];
    x = OBJECT_SCREEN_X(o, (short)gCameraXByDepth[DEPTH_FRONT]);
    y = (gWaterLevel - (short)gCameraYByDepth[DEPTH_FRONT]) * 72 / 64 + SCREEN_HEIGHT / 2;
    SpriteDrawShaded(&gOrderingTables[gDrawBufferIndex].ot[0x22], x, y, SPRITE_SHADE_NORMAL,
        &sprites[(o->animFrame >> 8) + 1]);
}

/* A fish that walks and spits an object of type + 1.
   timer >= 0: walks for that many frames, then stops if the player is ahead of it at about
   the same height (else it looks again after 30 frames).
   timer < 0: stands; counts down from windupStart to -0x8000 and spits at shotTime. */
void ShooterFishUpdateCommon(Object *o, ShooterParams *params) {
    int oldFlags;
    Player *player;
    int flags;

    oldFlags = (u_short)o->flags;
    if (o->timer >= 0) {
        if (oldFlags & OBJ_ON_GROUND) {
            if (--o->timer < 0) {
                o->timer = 30;
                player = &gPlayer;
                flags = o->flags;
                if ((o->x - player->x < 0) ? ((flags ^ OBJ_FACING_LEFT) & OBJ_FACING_LEFT)
                                           : (flags & OBJ_FACING_LEFT)) {
                    if (WITHIN(o->y - player->y, PIXELS(48))) {
                        o->timer = params->windupStart;
                    }
                }
            }
        }
        if (ObjectWalkTurnAtEdge(o, 0xF0, 0x30, ANIM_FRAME(6))) {
            goto kill;
        }
        /* state: turns left, -1 = no limit */
        if (((u_short)o->flags ^ oldFlags) & OBJ_FACING_LEFT) {
            if ((short)o->state >= 0) {
                if (--o->state < 0) {
                    goto kill;
                }
            }
        }
        return;
    }
    if (oldFlags & OBJ_ON_GROUND) {
        o->vx = 0;
        if (--o->timer == params->shotTime) {
            if (ObjectSpawnChild(o->x, o->y, o->type + 1, o->flags & OBJ_FACING_LEFT)) {
                SoundPlaySe(SE_SHOOT);
            }
        }
        if (o->timer == -0x8000) {
            o->timer = params->walkFrames + (ObjectNoise(o, 0) >> 2);
        }
    }
    if (ObjectFallAndMove(o)) {
        goto kill;
    }
    return;
kill:
    ObjectKill(o);
}

/* Pictures and fish of a bucket. Its counter `state` goes up by 1 in each frame: at `start`
   the bucket shakes, 60 frames later it throws `count` fish of type + 1, one every `step`
   frames, 60 frames after the last one the cycle begins again.
   always: throws also when the player is far away. */
void BucketUpdateSpawn(Object *o, short start, short count, short step, short always) {
    short i;
    short time;
    Player *player;

    o->animFrame = 0;
    if ((short)o->state >= start && (short)o->state < start + 0x30) {
        o->animFrame = (((o->state - start) << 6) & 0x300) + ANIM_FRAME(1);
    }
    for (i = 0; i < count; i++) {
        time = (u_short)o->state - (start + (i * step + 60));
        if ((u_short)time < 0x10) {
            o->animFrame = ((time << 6) & 0x300) + ANIM_FRAME(1);
        }
        if (time == 0) {
            player = &gPlayer;
            /* the player is at most 128 pixels above, 96 below and 192 to the side */
            if (always != 0
                || ((u32)(player->y - o->y + PIXELS(128)) <= PIXELS(128 + 96)
                    && WITHIN(player->x - o->x, PIXELS(192)))) {
                /* the sign bit is OBJ_FACING_LEFT: towards the player */
                if (ObjectSpawnChild(o->x, o->y, o->type + 1, (u32)(player->x - o->x) >> 31)) {
                    SoundPlaySe(SE_BUCKET_THROW);
                }
            }
        }
    }
    if ((short)o->state >= step * (count - 1) + start + 120) {
        o->state = 0;
    }
}

/* Small fish from a bucket.
   timer: 0 = in the air, > 0: flops on the floor (frames), < 0: walks.
   state: turns left; work30: frames in the air while it walks, it ends after 60. */
void SmallFishUpdate(Object *o) {
    u16 oldFlags;
    short frame;
    int hit;

    if (o->timer <= 0) {
        oldFlags = o->flags;
        if (ObjectWalkTurnAtWall(o, 0x1C0, 0x40, ANIM_FRAME(3))) {
            goto kill;
        }
        if (o->flags & OBJ_ON_GROUND) {
            if (o->timer != 0) {
                if (((u_short)o->flags ^ oldFlags) & OBJ_FACING_LEFT) {
                    if ((short)o->state >= 0) {
                        if (--o->state < 0) {
                            goto kill;
                        }
                    }
                }
            } else {
                o->timer = 1;
                o->animFrame = ANIM_FRAME(3);
            }
            o->work30 = 0;
            return;
        }
        if (++o->work30 > 60) {
            goto kill;
        }
        /* pictures 5-9 by vertical speed */
        frame = (o->vy >> 1) + ANIM_FRAME(7);
        if (frame < ANIM_FRAME(5)) {
            frame = ANIM_FRAME(5);
        }
        if (frame >= ANIM_FRAME(10)) {
            frame = ANIM_FRAME(10) - 1;
        }
        o->animFrame = frame;
        return;
    }
    APPLY_GRAVITY(o);
    hit = MapMoveBox4(o);
    if (hit & HIT_STUCK) {
kill:
        ObjectKill(o);
        return;
    }
    if (hit & HIT_FLOOR) {
        o->flags |= OBJ_ON_GROUND;
        if (o->timer > 60) {
            o->timer = -2;
        } else {
            o->vx = (ObjectRandom() & 0x1FF) - 0x100;
            o->vy = (ObjectRandom() & 0xFF) - 0x300;
        }
    } else {
        o->flags &= ~OBJ_ON_GROUND;
    }
    o->work30 = 0;
    o->timer++;
    o->animFrame = (o->vy >= 0) ? ANIM_FRAME(3) : ANIM_FRAME(4);
}

/* Flying fish. timer 0: flies in arcs and jumps up again below the map; it ends at a wall
   or beside the map. When it falls on a floor it flops for 90 frames (timer) and ends. */
void FlyingFishUpdate(Object *o) {
    int hit;
    int frame;

    if (o->timer == 0) {
        o->vy += 0x30;
        if (o->vy > OBJECT_MAX_SPEED) {
            o->vy = OBJECT_MAX_SPEED;
        }
        hit = MapMoveBox4(o);
        if (hit & (HIT_WALLS | HIT_STUCK)) {
            goto kill;
        }
        if (o->x < -PIXELS(32) || o->x > PIXELS(gMapPixelWidth) + PIXELS(32)) {
            ObjectVanish(o);
            return;
        }
        if (hit & HIT_FLOOR) {
            o->timer = 1;
        }
        if (hit & HIT_CEILING) {
            o->vy = 0;
        }
        if (o->y > PIXELS(gMapPixelHeight) + PIXELS(16)) {
            o->vy = -0x700;
        }
        /* pictures 0-4 by vertical speed */
        frame = (o->vy + 0x400) >> 1;
        if (frame < 0) {
            frame = 0;
        }
        if (frame >= ANIM_FRAME(5)) {
            frame = ANIM_FRAME(5) - 1;
        }
        o->animFrame = frame;
        return;
    }
    APPLY_GRAVITY(o);
    hit = MapMoveBox4(o);
    if (hit & HIT_STUCK) {
        goto kill;
    }
    if (hit & HIT_FLOOR) {
        o->flags |= OBJ_ON_GROUND;
        if (o->timer > 90) {
kill:
            ObjectKill(o);
            return;
        }
        o->vx = (ObjectRandom() & 0x1FF) - 0x100;
        o->vy = (ObjectRandom() & 0xFF) - 0x300;
    } else {
        o->flags &= ~OBJ_ON_GROUND;
    }
    o->timer++;
    o->animFrame = (o->vy >= 0) ? ANIM_FRAME(5) : ANIM_FRAME(6);
}

/* A drop fish from the map hangs in the air: work32 = pixels to the floor below it, at most
   20 tiles. One that a fish spat flies forward; state: turns left. */
int DropFishInit(Object *o, short from) {
    short i, tileY, index;
    u8 *shapes;

    if (from == SPAWN_FROM_MAP) {
        tileY = (o->y >> 11) + 1;
        index = (u_short)gMapWidth * ((o->y >> 11) + 1) + (o->x >> 11) - 1;
        for (i = 0; i < 20; i++) {
            shapes = &gMapShapes[index];
            if (shapes[0] != 0 || shapes[1] != 0 || tileY >= gMapHeight) {
                break;
            }
            index += gMapWidth;
            tileY++;
        }
        o->state = 0;
        o->work32 = (i + 1) << 3;
        o->y -= PIXELS(6);
    } else {
        o->state = 2;
        o->vy = -0x500;
        if (o->flags & OBJ_FACING_LEFT) {
            o->vx = -0x300;
        } else {
            o->vx = 0x300;
        }
    }
    return 0;
}

/* work32 > 0: hangs until the player is below it; state is then the time to the next blink.
   work32 < 0: shakes for 32 frames, then falls. 0: moves like a small fish. */
void DropFishUpdate(Object *o) {
    Player *player;
    int noise;
    short time;

    if (o->work32 == 0) {
        SmallFishUpdate(o);
        return;
    }
    if (o->work32 >= 0) {
        player = &gPlayer;
        if (WITHIN(o->x + kSinTable[(gStageFrameCount << 4) & 0x3F0] * 4 - player->x, PIXELS(8))
            && (u32)(player->y - o->y) <= PIXELS(o->work32)) {
            o->work32 = -0x20;
        }
        if (--o->state >= 5) {
            o->animFrame = ANIM_FRAME(10);
            return;
        }
        o->animFrame = ANIM_FRAME(11);
        if ((short)o->state < 0) {
            noise = (ObjectNoise(o, gStageFrameCount) + 0x80) >> 2;
            time = noise;
            if (noise >= 0x10) {
                time = noise + 0x2C;
            }
            o->state = time + 7;
        }
    } else {
        o->animFrame = (o->work32 & 4) ? ANIM_FRAME(10) : ANIM_FRAME(11);
        if (++o->work32 == 0) {
            o->vy = 0;
            o->vx = 0;
            o->state = 2;
            o->timer = 0;
        }
    }
}

/* Rotation of the snail (16 steps to a full turn) between side `from` and its neighbour `to` */
static inline int SnailCornerRotation(int from, int to) {
    int rotation = from << 2;

    if (((to - from) & 3) == 1) {
        return (rotation + 1) & 0xF;
    }
    return (rotation - 1) & 0xF;
}

/* Starts the turn round a corner to the side in bits 0-1 of direction: takes 12 frames
   (timer), work30 is the rotation of the first part and work32 of the rest.
   Returns 1 when the snail has turned five times more in one sense than in the other: it ends then. */
int SnailTurnCorner(Object *o, int direction) {
    u16 oldState;
    short newDirection, oldSide;
    short countStep, step;

    oldState = o->state;
    o->state = (oldState & ~SNAIL_SIDE_MASK) | (direction & SNAIL_SIDE_MASK);
    oldSide = oldState & SNAIL_SIDE_MASK;
    newDirection = o->state & SNAIL_DIRECTION_MASK;
    o->vx = kSnailTurnVelocity[newDirection].x;
    o->vy = kSnailTurnVelocity[newDirection].y;
    o->timer = 12;

    o->work30 = SnailCornerRotation(oldSide, newDirection);
    o->work32 = SnailCornerRotation(newDirection, oldSide);
    if (((((oldSide - newDirection) & 2) << 1) ^ (short)o->state) & SNAIL_SENSE) {
        o->state &= ~SNAIL_TURN_PICTURE_SET;
    } else {
        o->state |= SNAIL_TURN_PICTURE_SET;
    }
    if (!(o->state & SNAIL_NO_TURN_LIMIT)) {
        countStep = (((newDirection - oldSide) & 2) - 1) << 12;
        step = countStep;
        if (!(o->state & SNAIL_SENSE)) {
            step = -countStep;
        }
        o->state += step;
        /* 5 or -5 */
        if (((u_short)o->state & SNAIL_TURN_COUNT_MASK) == 0x5000
            || ((u_short)o->state & SNAIL_TURN_COUNT_MASK) == 0xB000) {
            return 1;
        }
    }
    return 0;
}

/* Rotation on a slope, by bits 0-3 of the tile shape */
static const u16 kSnailSlopeRotations[16] = {
    15, 15, 1, 1, 9, 9, 7, 7, 13, 13, 3, 3, 11, 11, 5, 5,
};

/* The snail attaches itself to the side that it hit */
#define SNAIL_ATTACH(o, hit)                                                                   \
    (o)->state = kSnailAttachDirection[((hit) >> 12) & 0xF] | ((o)->state & ~0xF)      \
        | (((o)->flags & OBJ_FACING_LEFT) << 2);                                         \
    (o)->timer = 0

#define HIT_ANY_SIDE (HIT_FLOOR | HIT_CEILING | HIT_WALLS)

/* Snail. Without SNAIL_ATTACHED it falls until it touches a surface; then it crawls along
   it, turns at inner and outer corners (timer > 0) and tilts on slopes.
   work30: rotation, 16 steps to a full turn. */
void SnailUpdate(Object *o) {
    short direction;
    int hit;
    short k, j;
    short tile, t;
    int x, y;
    int dx, dy;
    int newX, newY;
    short nextTile;

    direction = o->state & SNAIL_DIRECTION_MASK;
    if (!(o->state & SNAIL_ATTACHED)) {
        o->animFrame = 0;
        APPLY_GRAVITY(o);
        hit = CollideMove12x12((Player *)o);
        if (hit & HIT_STUCK) {
            goto kill;
        }
        if (hit & HIT_ANY_SIDE) {
            SNAIL_ATTACH(o, hit);
        }
        return;
    }
    if (o->timer != 0) {
        /* on the way round a corner */
        if (--o->timer == 4) {
            o->work30 = o->work32;
        }
        o->vy = 0;
        o->vx = 0;
        hit = CollideMove12x12((Player *)o);
        if (hit & HIT_STUCK) {
            goto kill;
        }
        if (hit & HIT_ANY_SIDE) {
            SNAIL_ATTACH(o, hit);
        }
        goto animate;
    }
    o->vx = kSnailCrawlVelocity[direction].x;
    o->vy = kSnailCrawlVelocity[direction].y;
    hit = CollideMove12x12((Player *)o);
    if (hit & HIT_STUCK) {
        goto kill;
    }
    if (!(hit & HIT_ANY_SIDE)) {
        o->animFrame = 0;
        o->state &= ~SNAIL_ATTACHED;
        return;
    }
    /* on a slope only the bits of CollideMove12x12 count for floor and ceiling; they are always set together
       with the usual ones, so this changes nothing */
    if (hit & (HIT12_SLOPE_LEFT | HIT12_SLOPE_RIGHT)) {
        hit &= 0xFFFF & ~(HIT_FLOOR | HIT_CEILING);
    }
    if (hit & HIT12_CEILING) {
        hit |= HIT_CEILING;
    }
    if (hit & HIT12_FLOOR) {
        hit |= HIT_FLOOR;
    }
    if (hit & kSnailWallFlags[direction]) {
        /* inner corner, or the edge of the map, where it turns back */
        if (((hit & HIT_WALL_LEFT) && (o->x >> 8) < 7)
            || ((hit & HIT_WALL_RIGHT) && (o->x >> 8) >= gMapPixelWidth - 6)) {
            o->flags ^= OBJ_FACING_LEFT;
            o->state ^= SNAIL_SENSE;
        } else {
            direction += (direction & SNAIL_SENSE) ? 1 : -1;
            if ((short)SnailTurnCorner(o, direction)) {
                goto kill;
            }
        }
    }
    if (o->timer != 0) {
        goto animate;
    }
    /* look for the surface below the snail: first solid pixel, then the last one of up to 4 */
    x = o->x + kSnailProbeOffset[direction].x;
    y = o->y + kSnailProbeOffset[direction].y;
    dx = kSnailProbeStep[direction].x;
    dy = kSnailProbeStep[direction].y;
    for (k = 0; k < 4; k++) {
        tile = MapTestPoint(x >> 8, y >> 8);
        if (tile != 0) {
            break;
        }
        x += dx;
        y += dy;
    }
    o->work30 = (o->state & SNAIL_SIDE_MASK) << 2;
    if (k < 4) {
        j = k;
    nextPixel:
        nextTile = MapTestPoint(x >> 8, y >> 8);
        if (nextTile != 0) {
            tile = nextTile;
            x += dx;
            y += dy;
            if (++j < 4) {
                goto nextPixel;
            }
        }
        if (j < 4) {
            /* high byte: shape of the tile, slopes from 0x10 on */
            t = tile >> 8;
            if ((t & 0x7F) >= 0x10 && ((kSnailSlopeMasks[direction & SNAIL_SIDE_MASK] >> (t & 0xF)) & 1)) {
                o->work30 = kSnailSlopeRotations[t & 0xF];
            }
        }
    }
    if (k < 4) {
        goto sawSurface;
    }
    if (o->state & SNAIL_SAW_SURFACE) {
        /* the surface has ended: outer corner */
        o->state &= ~SNAIL_SAW_SURFACE;
        newX = o->x + kSnailOuterCornerOffset[direction].x;
        newY = o->y + kSnailOuterCornerOffset[direction].y;
        if (MapTestBox12(newX >> 8, newY >> 8) == 0) {
            o->x = newX;
            o->y = newY;
            t = direction + ((direction & SNAIL_SENSE) ? -1 : 1);
            if ((short)SnailTurnCorner(o, t)) {
                goto kill;
            }
        }
    }
    goto animate;
kill:
    ObjectKill(o);
    return;
sawSurface:
    o->state |= SNAIL_SAW_SURFACE;
animate:
    /* 4 pictures of the crawl for each of the 4 rotations inside a quarter turn */
    k = ((o->work30 + 1) & 3) << 10;
    if (!(o->state & SNAIL_SENSE)) {
        k = ANIM_FRAME(8) - k;
    }
    if (o->timer != 0 && (o->state & SNAIL_TURN_PICTURE_SET)) {
        k += ANIM_FRAME(12);
    }
    o->animFrame = k | ((o->animFrame + 0x30) & 0x3FF);
}

/* As ObjectDraw, but turned by the quarter turns of the rotation; the stunned pictures are upright. */
void SnailDraw(Object *o) {
    SpriteDef *sprites;
    short x, y;
    int camY;

    sprites = &gSpriteDefs[o->def->spriteBase];
    x = OBJECT_SCREEN_X(o, (short)gCameraXByDepth[DEPTH_FRONT]);
    y = OBJECT_SCREEN_Y(o, (short)gCameraYByDepth[DEPTH_FRONT], camY);
    if (o->hookState != 0 && o->def->stunStarY != OBJ_STARS_NORMAL_PICTURE) {
        if (o->def->stunStarY != OBJ_STARS_NONE) {
            ObjectDrawStunStars(o, o->def->stunStarY, o->hookState);
        }
        if ((u_short)o->hookState >= 0x40 || (o->hookState & 8)) {
            if (o->hookState != HOOK_STATE_CAUGHT) {
                SpriteDraw(&gOrderingTables[gDrawBufferIndex].ot[0x21], x, y, o->flags, sprites);
            } else {
                SpriteDrawTaperedFullSize(&gOrderingTables[gDrawBufferIndex].ot[0x21], x, y, o->flags,
                    sprites, gPlayerCatchProgress >> 5);
            }
        }
    } else {
        SpriteDrawQuarterTurn(&gOrderingTables[gDrawBufferIndex].ot[0x21], x, y, o->flags,
            &sprites[(o->animFrame >> 8) + 1], ((o->work30 + 1) & 0xF) >> 2);
    }
}

/* Piranha: walks, turns at walls (state: turns left) and leaps at the player when he is near.
   timer: 0 = walks, 1 = jump out of the bucket, 2 = leap; it ends when it lands from the leap.
   work30: frames in the air, it ends after 45. */
void PiranhaUpdate(Object *o) {
    u16 oldFlags;
    short action;
    Player *player;

    oldFlags = o->flags;
    if (ObjectWalkTurnAtWall(o, 0x1C0, 0x40, ANIM_FRAME(6))) {
        goto kill;
    }
    if (!(o->flags & OBJ_ON_GROUND)) {
        if (++o->work30 > 45) {
            goto kill;
        }
    } else {
        o->work30 = 0;
    }
    action = o->timer;
    switch (action) {
    default:
        if (((u_short)o->flags ^ oldFlags) & OBJ_FACING_LEFT) {
            if ((short)o->state >= 0) {
                if (--o->state < 0) {
                    goto kill;
                }
            }
        }
        player = &gPlayer;
        if (!(o->flags & OBJ_ON_GROUND)) {
            return;
        }
        /* the player is at most 96 pixels above, 32 below and 80 to the side */
        if ((u32)(player->y - o->y + PIXELS(96)) > PIXELS(96 + 32)) {
            return;
        }
        if (!WITHIN(player->x - o->x, PIXELS(80))) {
            return;
        }
        o->timer = 2;
        o->vy = -0x600;
        if (o->flags & OBJ_FACING_LEFT) {
            o->vx = -0x280;
        } else {
            o->vx = 0x280;
        }
        return;
    case 1:
    case 2:
        if (o->flags & OBJ_ON_GROUND) {
            switch (action) {
            case 1:
                o->state = 2;
                o->timer = 0;
                break;
            case 2:
                goto kill;
            }
        }
        return;
    }
kill:
    ObjectKill(o);
}

/* Moves the first three perch points with the player. Birds can only sit on him while he
   stands still, upright or crouching; otherwise the points are disabled. */
void PerchUpdatePlayerPoints(void) {
    Player *player;
    short x, y;
    short i;
    short *offset;

    player = &gPlayer;
    x = (u32)player->x >> 8;
    y = (u32)player->y >> 8;
    if ((gPlayer.flags & (PLAYER_ON_LADDER | PLAYER_ON_LEDGE | PLAYER_WALKING | PLAYER_ON_GROUND))
        == PLAYER_ON_GROUND) {
        if (player->bodyFrame != PLAYER_FRAME_STAND && player->bodyFrame != PLAYER_FRAME_CROUCH) {
            goto disable;
        }
        offset = (player->bodyFrame == PLAYER_FRAME_STAND) ? kPerchOffsetsStand : kPerchOffsetsCrouch;
        for (i = 0; i < 3; i++) {
            gPerchPoints[i].flags &= ~PERCH_DISABLED;
            if (player->flags & PLAYER_FACING_LEFT) {
                gPerchPoints[i].x = x + *offset++;
            } else {
                gPerchPoints[i].x = x - *offset++;
            }
            gPerchPoints[i].y = y + *offset++;
        }
        return;
    }
disable:
    for (i = 0; i < 3; i++) {
        gPerchPoints[i].flags |= PERCH_DISABLED;
    }
}

/* Draws a bird at its depth (work32, see PerchPoint.depth; / 4 = layers of the camera):
   smaller and darker the further back. 8 pictures facing left, then 8 facing right. */
void BirdDraw(Object *o) {
    SpriteDef *sprites;
    short depth;
    int layer;
    int x, y;

    depth = o->work32;
    sprites = &gSpriteDefs[o->def->spriteBase];
    layer = depth / 4;
    x = (o->x >> 8) * (layer + 0x40) / 64 - (u_short)gCameraXByDepth[layer + DEPTH_FRONT] + SCREEN_WIDTH / 2;
    y = (o->y >> 8) * (layer + 0x40) / 64 - (u_short)gCameraYByDepth[layer + DEPTH_FRONT] + SCREEN_HEIGHT / 2;
    if (!(o->flags & OBJ_FACING_LEFT)) {
        sprites += 8;
    }
    SpriteDrawShaded(&gOrderingTables[gDrawBufferIndex].ot[layer + 0x25], x, y, depth + SPRITE_SHADE_NORMAL,
        sprites + (o->animFrame >> 8));
}

/* PerchAddPoint; the result is the index of the new point, 1 when the list is full */
static inline u16 PerchAddPointInline(short x, short y, short depth, short flags) {
    if (gPerchPointCount >= PERCH_POINT_MAX) {
        return 1;
    }
    gPerchPoints[gPerchPointCount].x = x;
    gPerchPoints[gPerchPointCount].y = y;
    gPerchPoints[gPerchPointCount].depth = depth;
    gPerchPoints[gPerchPointCount].flags = flags;
    return gPerchPointCount++;
}

/* The bird starts on a perch point of its own.
   timer: frames until it flies off; work30: until the next change of the animation. */
int BirdInitNear(Object *o) {
    o->state = BIRD_MOVES | BIRD_SIT;
    o->y -= PIXELS(6);
    o->timer = (ObjectRandom() & 0x3FF) + 240;
    o->work30 = 1;
    o->work32 = 0;
    o->state |= PerchAddPointInline(o->x >> 8, o->y >> 8, 0, PERCH_OCCUPIED) << BIRD_PERCH_SHIFT;
    return 0;
}

/* The same in the background. */
int BirdInitFar(Object *o) {
    o->state = BIRD_MOVES | BIRD_SIT;
    o->y -= PIXELS(6);
    o->timer = (ObjectRandom() & 0x3FF) + 240;
    o->work30 = 1;
    o->work32 = 0;
    o->state |= PerchAddPointInline(o->x >> 8, o->y >> 8, -0x20, PERCH_OCCUPIED) << BIRD_PERCH_SHIFT;
    return 0;
}

/* Every 4 frames while a bird flies fast enough: looks for the nearest free perch point at the
   place it reaches when it slows down from now on. Starts BIRD_APPROACH and returns 1 when there is one. */
int BirdTryApproachPerch(Object *o) {
    int vx, speed, distance, targetX;
    u16 x, y;
    short i, best, bestDistance;
    short dx, dy, absDx, absDy;
    PerchPoint *point;
    int accel;

    if ((o->timer & 3) || WITHIN(o->vx, 0x17F)) {
        return 0;
    }
    vx = o->vx;
    if (vx >= 0) {
        speed = vx;
    } else {
        speed = -vx;
    }
    distance = speed * 32 - 0x800;
    if (vx >= 0) {
        targetX = o->x + distance;
    } else {
        targetX = o->x - distance;
    }
    point = gPerchPoints;
    x = (u32)targetX >> 8;
    bestDistance = 0x100;
    best = -1;
    y = (u32)o->y >> 8;
    for (i = 0; i < gPerchPointCount; point++, i++) {
        if (point->flags & PERCH_OCCUPIED) {
            continue;
        }
        dx = x - point->x;
        if (!WITHIN_SHORT(dx, 4)) {
            continue;
        }
        dy = y - point->y;
        if (!WITHIN_SHORT(dy, 0x20)) {
            continue;
        }
        absDx = dx;
        if (dx < 0) {
            absDx = -dx;
        }
        absDy = dy;
        if (dy < 0) {
            absDy = -dy;
        }
        if (bestDistance > absDx + absDy) {
            bestDistance = absDx + absDy;
            best = i;
        }
    }
    if (best < 0) {
        return 0;
    }
    point = &gPerchPoints[best];
    accel = ((PIXELS(point->y) - o->y) / 16 - (o->vy / 16) * 2) / 2;
    if (!WITHIN_SHORT(accel, 0xC0)) {
        return 0;
    }
    o->work30 = accel;
    o->timer = 40;
    o->state = (u_short)((o->state & ~(BIRD_PERCH_MASK << BIRD_PERCH_SHIFT | BIRD_ACTION_MASK))
        | ((best << BIRD_PERCH_SHIFT) | BIRD_APPROACH));
    return 1;
}

/* Lets the bird flap for a random time: the same as BirdStartFlapping */
static inline void BirdStartFlappingInline(Object *o) {
    o->work30 = (ObjectRandom() & 0x1FF) - 0x100;
    o->timer = (ObjectRandom() & 0x3F) + 90;
    o->state = (o->state & ~BIRD_ACTION_MASK) | BIRD_FLAP;
}

/* vx goes to `speed` by 8 per frame */
#define BIRD_STEER(o, speed)      \
    if ((o)->vx != speed) {       \
        if ((o)->vx < speed) {    \
            (o)->vx += 8;         \
        } else {                  \
            (o)->vx -= 8;         \
        }                         \
    }

/* Bird. vy is in 1/16 of the unit of vx. Speed in flight 0x1C0 to the side it faces.
   timer: frames until the next action; BIRD_TURN: bit 0 = turns to the right.
   work30: vertical speed (BIRD_FLAP) or acceleration (BIRD_APPROACH); work32: depth. */
void BirdUpdate(Object *o) {
    PerchPoint *point;
    int speed;

    switch (o->state & BIRD_ACTION_MASK) {
    default:
    case BIRD_SIT:
        point = &gPerchPoints[((u_short)o->state >> BIRD_PERCH_SHIFT) & BIRD_PERCH_MASK];
        o->x = PIXELS(point->x);
        o->y = PIXELS(point->y);
        o->work32 = point->depth;
        if (o->state & BIRD_MOVES) {
            o->animFrame += 0x40;
            if (o->animFrame >= ANIM_FRAME(2)) {
                o->animFrame &= 0xFF;
            }
        } else {
            o->animFrame = 0;
        }
        if (--o->work30 < 0) {
            o->state ^= BIRD_MOVES;
            if (o->state & BIRD_MOVES) {
                o->work30 = 90;
            } else {
                o->work30 = (ObjectRandom() & 0xFF) + 30;
            }
        }
        if (!(point->flags & PERCH_DISABLED) && --o->timer != 0) {
            return;
        }
        if (!(o->state & BIRD_NOT_PERCHED)) {
            gPerchPoints[((u_short)o->state >> BIRD_PERCH_SHIFT) & BIRD_PERCH_MASK].flags &= ~PERCH_OCCUPIED;
        }
        o->vx = (ObjectRandom() & 0xFF) - 0x80;
        o->vy = -0x1000;
        BirdStartFlappingInline(o);
        return;
    case BIRD_FLAP:
        if (o->work32 != 0) {
            o->work32 += (o->work32 >= 0) ? -1 : 1;
        }
        speed = 0x1C0;
        o->animFrame = ((o->animFrame - 0x1A0) & 0x1FF) + ANIM_FRAME(2);
        if (o->flags & OBJ_FACING_LEFT) {
            speed = -0x1C0;
        }
        BIRD_STEER(o, speed);
        speed = o->work30 * 16;
        if (o->vy != speed) {
            if (o->vy < speed) {
                o->vy += 0x80;
            } else {
                o->vy -= 0x80;
            }
        }
        BirdTryApproachPerch(o);
        if (--o->timer == 0) {
            if ((u_short)ObjectRandom() < 0xC000) {
                o->timer = 60;
                o->state = (o->state & ~BIRD_ACTION_MASK) | BIRD_GLIDE;
            } else {
                o->timer = o->flags & OBJ_FACING_LEFT;
                o->state = (o->state & ~BIRD_ACTION_MASK) | BIRD_TURN;
            }
        }
        break;
    case BIRD_GLIDE:
        if (o->work32 != 0) {
            o->work32 += (o->work32 >= 0) ? -1 : 1;
        }
        speed = 0x1C0;
        o->animFrame = ANIM_FRAME(4);
        if (o->flags & OBJ_FACING_LEFT) {
            speed = -0x1C0;
        }
        BIRD_STEER(o, speed);
        o->vy += 0x40;
        if (o->vy >= 0x800) {
            o->vy -= 0x800;
        }
        BirdTryApproachPerch(o);
        if (--o->timer == 0) {
            BirdStartFlappingInline(o);
        }
        break;
    case BIRD_TURN:
        /* comes nearer to the camera while it turns */
        if (o->work32 <= 0x20) {
            o->work32++;
        }
        if (WITHIN(o->vx, 0xC0)) {
            o->animFrame = ANIM_FRAME(5);
        } else {
            o->animFrame = ANIM_FRAME(4);
        }
        if (o->vx <= 0) {
            o->flags |= OBJ_FACING_LEFT;
        } else {
            o->flags &= ~OBJ_FACING_LEFT;
        }
        speed = (o->timer & 1) ? 0x1C0 : -0x1C0;
        BIRD_STEER(o, speed);
        o->vy += 0x40;
        if (o->vy >= 0x800) {
            o->vy -= 0x800;
        }
        if (WITHIN(o->vx - speed, 8)) {
            if ((u_short)ObjectRandom() < 0x6000) {
                o->timer ^= 1;
            } else {
                o->timer = 30;
                o->state = (o->state & ~BIRD_ACTION_MASK) | BIRD_GLIDE;
            }
        }
        break;
    case BIRD_APPROACH:
        if (o->work30 < 0) {
            o->animFrame = ((o->animFrame - 0x1A0) & 0x1FF) + ANIM_FRAME(2);
        } else {
            o->animFrame = ANIM_FRAME(4);
        }
        /* slows down; the rest begins when it has nearly stopped */
        if (o->vx >= 0) {
            o->vx -= 4;
            if (o->vx < 5) {
                break;
            }
        } else {
            o->vx += 4;
            if (o->vx >= -4) {
                break;
            }
        }
        point = &gPerchPoints[((u_short)o->state >> BIRD_PERCH_SHIFT) & BIRD_PERCH_MASK];
        o->vy += o->work30;
        if (point->depth != o->work32) {
            if (point->depth < o->work32) {
                o->work32--;
            } else {
                o->work32++;
            }
        }
        if (point->flags & PERCH_OCCUPIED) {
            BirdStartFlappingInline(o);
        }
        if (WITHIN_SHORT((o->x >> 8) - point->x, 2) && WITHIN_SHORT((o->y >> 8) - point->y, 2)) {
            if ((point->flags & (PERCH_OCCUPIED | PERCH_DISABLED)) || (u_short)ObjectRandom() < 0x4000) {
                BirdStartFlappingInline(o);
            } else {
                point->flags |= PERCH_OCCUPIED;
                o->state = (o->state & ~BIRD_ACTION_MASK) | BIRD_MOVES | BIRD_SIT;
                o->timer = (ObjectRandom() & 0x3FF) + 240;
                o->work30 = 1;
            }
        }
        if (--o->timer == 0) {
            BirdStartFlappingInline(o);
        }
        break;
    }
    o->x += o->vx;
    o->y += o->vy / 16;
    /* 32 pixels beside the map it comes in again at the other side */
    if ((u_short)((o->x >> 8) + 0x20) >= (u_short)gMapPixelWidth + 0x40) {
        if (o->x >= 0) {
            o->x = -0x20; /* less than a pixel; probably -PIXELS(32) was meant */
        } else {
            o->x = PIXELS(gMapPixelWidth) + PIXELS(32);
        }
    }
    if (o->y < -PIXELS(32)) {
        o->y = -PIXELS(32);
        o->vy = 0x2000;
    }
    /* rises when it is less than 48 pixels above the water */
    if (o->y >= PIXELS(gWaterLevel) - PIXELS(48)) {
        o->work30 = -0x80;
        if ((o->state & BIRD_ACTION_MASK) != BIRD_FLAP) {
            o->timer = (ObjectRandom() & 0x3F) + 90;
            o->state = (o->state & ~BIRD_ACTION_MASK) | BIRD_FLAP;
        }
    }
}

/* Medium splash */
void SplashUpdateFast(Object *o) {
    o->animFrame += 0xA0;
    if (o->animFrame >= ANIM_FRAME(7)) {
        ObjectVanish(o);
    }
}

/* Small and large splash */
void SplashUpdateSlow(Object *o) {
    o->animFrame += 0x40;
    if (o->animFrame >= ANIM_FRAME(6)) {
        ObjectVanish(o);
    }
}

/* Puff of smoke. After its 13 pictures it ends or becomes the object that ObjectSpawnInPuff
   prepared: work32 = its flags (0: none), work30 = its type, bit 15: also next to the player.
   Without that bit it does not appear within 32 pixels of him; nor where it is stuck. */
void PuffUpdate(Object *o) {
    u16 typeAndFlag;
    Player *player;

    o->animFrame += 0x50;
    if (o->animFrame < ANIM_FRAME(13)) {
        return;
    }
    o->flags = o->work32;
    if (!(o->flags & OBJ_ACTIVE)) {
        return;
    }
    typeAndFlag = o->work30;
    o->work32 = 0;
    o->work30 = 0;
    o->animFrame = 0;
    o->type = typeAndFlag & 0xFF;
    o->def = &gObjectDefs[typeAndFlag & 0xFF];
    player = &gPlayer;
    if ((!(typeAndFlag & 0x8000)
         && WITHIN(player->y - o->y, PIXELS(32))
         && WITHIN(player->x - o->x, PIXELS(32)))
        || (o->def->move(o) & HIT_STUCK)) {
        o->flags = 0;
    }
}

/* Refuses when the backpack of this stage has been taken. */
int BackpackInit(Object *o) {
    o->y += PIXELS(2);
    return gStageRunFlags & STAGE_RUN_LIFE_TAKEN;
}
