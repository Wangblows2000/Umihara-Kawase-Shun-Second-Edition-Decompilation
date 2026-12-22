/* Bosses: init callbacks and short update callbacks of the frog, exit ladder, legged
   barrel, squids, door boards and pufferfish, and parts of the long ones in boss_update.c. */
#include "common.h"
#include "game/collision.h"
#include "game/enemy.h"
#include "game/gimmick.h"
#include "game/map.h"
#include "game/object.h"
#include "game/player.h"
#include "game/sound.h"
#include "game/util.h"

/* Defined here: reached through $gp */
short gMapPixelHeight;
u8 *gMapShapes;
u8 *gMapAttrs;
short gMapWidth;

extern short gDoorTiles[];

#ifndef DREAMCAST /* the headers have the real types there */
int MathAtan2(int x, int y);
#endif

/* In water the stunned frog floats to the surface (the same formula as in FrogUpdate). */
void FrogUpdateStunned(Object *o) {
    int depth;

    if ((o->y >> 8) >= gWaterLevel) {
        depth = o->y - PIXELS(gWaterLevel) - PIXELS(24);
        if (depth >= PIXELS(8)) {
            depth = PIXELS(8);
        }
        if (depth < -PIXELS(16)) {
            depth = -PIXELS(16);
        }
        o->vy -= depth >> 6;
        if (o->vy < -0x200) {
            o->vy = -0x200;
        }
        if (o->vy > 0x200) {
            o->vy = 0x200;
        }
        o->vy -= OBJECT_GRAVITY;
    }
    ObjectUpdateStunned(o);
}

/* Measures how far the ladder can unroll: work30 = pixels down to the first pair of open
   tiles that is not marked for it (MAP_MARK_EXIT_LADDER, 0). state: pixels unrolled. */
int ExitLadderInit(Object *o) {
    short i;
    short tileY;
    short index;

    index = (u16)gMapWidth * ((o->y >> 11) + 1) + (o->x >> 11) - 1;
    tileY = (o->y >> 11) + 1;
    for (i = 0; ; i++, index += gMapWidth) {
        if (!(gMapShapes[index] | gMapShapes[index + 1])) {
            if (gMapAttrs[index] != MAP_MARK_EXIT_LADDER || gMapAttrs[index + 1] != 0) {
                break;
            }
        }
        /* original: compares a tile row with the height in pixels */
        if (tileY + i >= gMapPixelHeight) {
            break;
        }
    }
    o->work30 = (i + 1) << 3;
    o->state = 0;
    return 0;
}

/* Creates the hook target (type + 1), whose state is the slot number of the barrel. */
int LeggedBarrelInit(Object *o) {
    Object *target;

    o->state = -2;
    o->timer = 1;
    ObjectDefMarkNeeded(o->type + 1);
    ObjectDefMarkNeeded(OBJ_TYPE_BLUE_FISH);
    /* occupies its slot while the other object is created */
    o->flags |= OBJ_ACTIVE;
    target = ObjectSpawn(o->x, o->y, o->type + 1, o->flags & (OBJ_FACING_LEFT | OBJ_ON_GROUND), SPAWN_ATTACHED);
    if (target) {
        target->state = o - gObjects;
    }
    o->flags &= ~OBJ_ACTIVE;
    o->y -= PIXELS(6);
    return 0;
}

void LeggedBarrelUpdate(Object *o) {
    LeggedBarrelRunScript(o);
    if (ObjectMoveAndLand(o)) {
        ObjectKill(o);
    }
}

int BarrelHookTargetInit(void) {
    return 0;
}

/* Moves the target with its barrel: the same as BarrelHookTargetFollow */
static inline void BarrelHookTargetFollowInline(Object *o) {
    Object *barrel = &gObjects[o->state];

    if (!(barrel->flags & OBJ_ACTIVE)) {
        ObjectVanish(o);
    } else {
        o->vx = barrel->x - o->x;
        o->vy = barrel->y + kBarrelHookTargetOffsetY[barrel->animFrame >> 8] - o->y;
    }
}

/* The line holds the target, but does not pull it away from the barrel. */
void BarrelHookTargetUpdateHooked(Object *o, Player *player) {
    BarrelHookTargetFollowInline(o);
    ObjectMoveHookedNoPull(o, player);
}

void BarrelHookTargetUpdate(Object *o) {
    BarrelHookTargetFollowInline(o);
    ObjectMoveAndLand(o);
}

/* timer: frames until the next squid; work30: slot of the leader, -1 = none. */
int SquidSwarmInit(Object *o) {
    ObjectDefMarkNeeded(o->type + 1);
    o->state = SQUID_WAVE_WAITING;
    o->timer = 120;
    o->work30 = -1;
    return 0;
}

/* timer: direction in which the squid swims; it starts towards the player. */
int SquidInit(Object *o, short from) {
    if (from == SPAWN_IN_PUFF) {
        o->timer = MathAtan2((gPlayer.x - o->x) >> 8, (gPlayer.y - o->y) >> 8);
    }
    return 0;
}

/* A stun takes at most 30 frames; after it the squid no longer follows its wave. */
void SquidUpdateStunned(Object *o) {
    if (o->hookState > 30) {
        o->hookState = 30;
    }
    if (o->hookState) {
        ObjectUpdateStunned(o);
    } else {
        o->animFrame = 0;
        o->work30 = 0;
        o->state = (o->state & ~SQUID_WAVE_MASK) | SQUID_WAVE_INDEPENDENT;
    }
}

int DoorBoardsInit(Object *o) {
    o->y -= PIXELS(8);
    return 0;
}

/* When the boss is defeated the boards vanish and exit door 0 is entered in the map. */
void DoorBoardsUpdate(Object *o) {
    short index;

    if (gBossDefeated) {
        /* (short): needed for the code of the original */
        index = (o->y >> 11) * (short)gMapWidth + (o->x >> 11) - 1;
        gMapAttrs[index] = MAP_MARK_DOOR;
        gMapAttrs[index + 1] = 0;
        gDoorTiles[0] = index;
        SoundPlaySe(SE_PUFF);
        ObjectKill(o);
    }
}

/* timer: rotation; work30: scale. */
int PufferfishInit(Object *o) {
    o->state = PUFFER_FULL_HITS;
    o->work30 = PUFFER_SCALE_NORMAL;
    o->timer = 0;
    return 0;
}

void PufferfishUpdate(Object *o) {
    if (PufferfishUpdateStates(o)) {
        ObjectKill(o);
    }
}

/* Returns 1 when there is no terrain from 8 tiles below the object up to 1 below it, dx tiles
   ahead, or when that place is beside the map. Not called: TadpoleUpdateCommon has a copy of it. */
int ObjectNoGroundAhead(Object *o, short dx) {
    int x;
    short n; /* column, then loop counter: one variable, as the code of the original needs it */
    u16 width;
    short index;

    x = o->x >> 11;
    if (o->flags & OBJ_FACING_LEFT) {
        x -= dx;
        n = x;
    } else {
        x += dx;
        n = x;
    }
    width = gMapWidth;
    if ((u16)n < width) {
        index = n + ((o->y >> 11) + 8) * (short)width;
        for (n = 0; n < 8; n++) {
            if (gMapShapes[index]) {
                break;
            }
            index -= width;
        }
        if (n < 8) {
            goto found;
        }
    }
    return 1;
found:
    return 0;
}

/* The functions from here on are not called: boss_update.c and the callbacks above have
   copies of them. */

/* Moves vx towards `target` by at most `step`. */
void ObjectApproachVelX(Object *o, short target, short step) {
    if (o->vx >= target) {
        o->vx -= step;
        if (o->vx < target) {
            o->vx = target;
        }
    } else {
        o->vx += step;
        if (o->vx >= target) {
            o->vx = target;
        }
    }
}

/* Faces the direction of vx; pictures 9-14 in a cycle. */
void LeggedBarrelAnimateWalk(Object *o) {
    if (o->vx > 0) {
        o->flags &= ~OBJ_FACING_LEFT;
    }
    if (o->vx < 0) {
        o->flags |= OBJ_FACING_LEFT;
    }
    o->animFrame += 0x30;
    if (o->animFrame < ANIM_FRAME(9)) {
        o->animFrame = (o->animFrame & 0xFF) | ANIM_FRAME(14);
    }
    if (o->animFrame >= ANIM_FRAME(15)) {
        o->animFrame = (o->animFrame & 0xFF) | ANIM_FRAME(9);
    }
}

/* Sets the speed with which the target reaches the upper part of the barrel in this frame;
   it ends when the barrel is gone. */
void BarrelHookTargetFollow(Object *o) {
    Object *barrel = &gObjects[o->state];

    if (!(barrel->flags & OBJ_ACTIVE)) {
        ObjectVanish(o);
    } else {
        o->vx = barrel->x - o->x;
        o->vy = barrel->y + kBarrelHookTargetOffsetY[barrel->animFrame >> 8] - o->y;
    }
}

/* Turns the direction (timer) by `step` the shorter way to the wanted one (work32). */
void SquidTurnToTarget(Object *o, short step) {
    short side;

    if (o->work32 != o->timer) {
        side = (o->work32 - o->timer) & ANGLE_HALF;
        if (side) {
            o->timer -= step;
        } else {
            o->timer += step;
        }
        if ((side ^ (o->work32 - o->timer)) & ANGLE_HALF) {
            o->timer = o->work32;
        }
    }
}

/* Pictures 0-5 in a cycle. */
void PufferfishAnimate(Object *o, short step) {
    o->animFrame += step;
    if (o->animFrame >= ANIM_FRAME(6)) {
        o->animFrame &= 0xFF;
    }
}

/* Turns the rotation (timer) back to 0. */
void PufferfishTurnUpright(Object *o, short step) {
    if (o->timer) {
        if (o->timer & ANGLE_HALF) {
            o->timer += step;
            if (!(o->timer & ANGLE_HALF)) {
                o->timer = 0;
            }
        } else {
            o->timer -= step;
            if (o->timer & ANGLE_HALF) {
                o->timer = 0;
            }
        }
    }
}

/* Brings the scale (work30) back to normal. */
void PufferfishRestoreScale(Object *o, short step) {
    if (o->work30) {
        if (o->work30 >= PUFFER_SCALE_NORMAL) {
            o->work30 -= step;
            if (o->work30 < PUFFER_SCALE_NORMAL) {
                o->work30 = PUFFER_SCALE_NORMAL;
            }
        } else {
            o->work30 += step;
            if (o->work30 >= PUFFER_SCALE_NORMAL) {
                o->work30 = PUFFER_SCALE_NORMAL;
            }
        }
    }
}
