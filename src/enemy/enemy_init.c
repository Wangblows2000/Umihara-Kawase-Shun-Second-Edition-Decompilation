/* Enemies: init callbacks of fish, buckets, snails and bird perches, and the short
   update callbacks. The init callbacks return 1 to refuse the object. */
#include "common.h"
#include "game/collision.h"
#include "game/enemy.h"
#include "game/object.h"

/* Defined here: reached through $gp */
short gPerchPointCount;

short ObjectRandom(void);

/* Spawn cycle of the buckets, arguments of BucketUpdateSpawn: start, count, step, always */
#define SMALL_FISH_BUCKET_CYCLE 240, 3, 20, 0
#define FLYING_FISH_BUCKET_CYCLE 300, 3, 8, 1
#define PIRANHA_BUCKET_CYCLE 180, 1, 16, 0

/* Lies on the floor and moves with it. */
void BackpackUpdate(Object *o) {
    o->animFrame = 0;
    ObjectApplyFloorFriction(o);
    if (ObjectFallAndMove(o)) {
        ObjectKill(o);
    }
}

/* Start of a walking fish. state: turns left before it ends, -1 = no limit.
   Refuses a place in which it is stuck. */
static inline int WalkFishInitInline(Object *o, short from) {
    int hit;

    switch (from) {
    case SPAWN_FROM_MAP:
        o->state = -1;
        o->y -= PIXELS(8);
        break;
    case SPAWN_IN_PUFF:
    default:
        o->state = 1;
        o->vy = 0x800;
        o->y -= PIXELS(8);
        hit = CollideMove16x32((Player *)o);
        o->vy = 0;
        if (hit & HIT_STUCK) {
            return 1;
        }
        ObjectFacePlayer(o);
        return 0;
    case SPAWN_CHILD:
        o->state = 3;
        o->vy = -0x800;
        o->y -= PIXELS(16);
        o->vx = (ObjectRandom() & 0x3FF) - 0x200;
        if (o->vx < 0) {
            o->flags |= OBJ_FACING_LEFT;
        } else {
            o->flags &= ~OBJ_FACING_LEFT;
        }
        break;
    }
    return 0;
}

int WalkFishInit(Object *o, short from) {
    return WalkFishInitInline(o, from);
}

/* Walks to and fro; ends when it is stuck or has turned too often (state). */
void WalkFishUpdate(Object *o) {
    u16 oldFlags = o->flags;

    if (ObjectWalkTurnAtEdge(o, 0xF0, 0x30, ANIM_FRAME(6)) == 0) {
        if (!(((u16)o->flags ^ oldFlags) & OBJ_FACING_LEFT)) {
            return;
        }
        if (o->state < 0) {
            return;
        }
        if (--o->state >= 0) {
            return;
        }
    }
    ObjectKill(o);
}

/* As WalkFishInit; one from the map also needs the sprites of what it spits (type + 1). */
int ShooterFishInit(Object *o, short from) {
    if (from == SPAWN_FROM_MAP) {
        ObjectDefMarkNeeded(o->type + 1);
    }
    return WalkFishInitInline(o, from);
}

/* ShooterFishUpdateCommon and the pictures while it stands and spits (timer < 0). */
void ShooterFishUpdate(Object *o) {
    ShooterParams *params = kShooterParams;
    short time;

    ShooterFishUpdateCommon(o, params);
    if (o->timer < 0) {
        if (o->flags & OBJ_ON_GROUND) {
            if (o->timer < params->shotTime + 40) {
                time = o->timer - params->shotTime;
                if (time < 0) {
                    goto spit;
                }
                if (time & 8) {
                    o->animFrame = ANIM_FRAME(7);
                    return;
                }
            }
            o->animFrame = ANIM_FRAME(6);
            return;
        spit:
            o->animFrame = ANIM_FRAME(8);
        } else {
            o->animFrame = 0;
        }
    }
}

/* Starts at the mouth of the fish. */
int PelletInit(Object *o, short from) {
    if (from == SPAWN_CHILD) {
        o->vy = -0xC0;
        o->y -= PIXELS(32);
        if (o->flags & OBJ_FACING_LEFT) {
            o->vx = -0x1C0;
            o->x -= PIXELS(12);
        } else {
            o->vx = 0x1C0;
            o->x += PIXELS(12);
        }
    }
    return 0;
}

/* Bounces along the floor. Ends at a wall, after 45 frames without floor contact (timer)
   or 180 frames in all (state). */
void PelletUpdate(Object *o) {
    u32 hit;

    o->animFrame += 0x60;
    if (o->animFrame >= ANIM_FRAME(3)) {
        o->animFrame &= 0xFF;
    }
    o->vy += 0x40;
    if (o->vy > 0x400) {
        o->vy = 0x400;
    }
    hit = ObjectMoveBox4(o);
    if (hit & (HIT_WALLS | HIT_STUCK)) {
        goto kill;
    }
    if (!(hit & HIT_FLOOR)) {
        if (++o->timer >= 45) {
            goto kill;
        }
    } else {
        o->timer = 0;
        o->vy = -(o->vy / 2) - 0x100;
        if (o->vy > -0x180) {
            o->vy = -0x180;
        }
    }
    if (++o->state < 180) {
        return;
    }
kill:
    ObjectKill(o);
}

/* A bucket needs the sprites of the fish it throws (type + 1). */
int BucketInit(Object *o, short from) {
    if (from == SPAWN_FROM_MAP) {
        o->y -= PIXELS(8);
        ObjectDefMarkNeeded(o->type + 1);
    }
    return 0;
}

/* The bucket goes on throwing fish while it hangs on the line. */
void SmallFishBucketUpdateHooked(Object *o, Player *player) {
    ObjectUpdateHooked(o, player);
    o->state++;
    BucketUpdateSpawn(o, SMALL_FISH_BUCKET_CYCLE);
}

void SmallFishBucketUpdate(Object *o) {
    o->state++;
    ObjectApplyFloorFriction(o);
    if (ObjectFallAndMove(o)) {
        ObjectKill(o);
    } else {
        BucketUpdateSpawn(o, SMALL_FISH_BUCKET_CYCLE);
    }
}

/* Jumps out of the bucket. state: turns left. */
int SmallFishInit(Object *o) {
    o->state = 2;
    o->timer = 0;
    o->vy = -0x600;
    if (o->flags & OBJ_FACING_LEFT) {
        o->vx = -0x100;
    } else {
        o->vx = 0x100;
    }
    return 0;
}

/* After the stun the fish flops on the floor again (timer, see SmallFishUpdate). */
void SmallFishUpdateStunned(Object *o) {
    o->timer = 0;
    ObjectUpdateStunned(o);
}

void FlyingFishBucketUpdateHooked(Object *o, Player *player) {
    ObjectUpdateHooked(o, player);
    o->state++;
    BucketUpdateSpawn(o, FLYING_FISH_BUCKET_CYCLE);
}

void FlyingFishBucketUpdate(Object *o) {
    o->state++;
    ObjectApplyFloorFriction(o);
    if (ObjectFallAndMove(o)) {
        ObjectKill(o);
    } else {
        BucketUpdateSpawn(o, FLYING_FISH_BUCKET_CYCLE);
    }
}

int FlyingFishInit(Object *o) {
    o->vy = -0x600;
    if (o->flags & OBJ_FACING_LEFT) {
        o->vx = -0x180;
    } else {
        o->vx = 0x180;
    }
    return 0;
}

/* The snail falls first and attaches itself to the surface it touches. */
int SnailInit(Object *o, short from) {
    if (from == SPAWN_FROM_MAP) {
        o->state |= SNAIL_NO_TURN_LIMIT;
    } else {
        ObjectFacePlayer(o);
    }
    o->y += PIXELS(2);
    o->state |= SNAIL_SAW_SURFACE;
    o->state = (o->state & ~SNAIL_DIRECTION_MASK) | ((o->flags & OBJ_FACING_LEFT) << 2);
    return 0;
}

/* The snail lets go of its surface when the stun ends. */
void SnailUpdateStunned(Object *o) {
    if (o->hookState) {
        ObjectUpdateStunned(o);
    } else {
        o->animFrame = 0;
        o->work30 = 0;
        o->state &= ~SNAIL_ATTACHED;
    }
}

void PiranhaBucketUpdateHooked(Object *o, Player *player) {
    ObjectUpdateHooked(o, player);
    o->state++;
    BucketUpdateSpawn(o, PIRANHA_BUCKET_CYCLE);
}

void PiranhaBucketUpdate(Object *o) {
    o->state++;
    ObjectApplyFloorFriction(o);
    if (ObjectFallAndMove(o)) {
        ObjectKill(o);
    } else {
        BucketUpdateSpawn(o, PIRANHA_BUCKET_CYCLE);
    }
}

/* state: turns left, -1 = no limit; the other fields: see PiranhaUpdate. */
int PiranhaInit(Object *o, short from) {
    int hit;

    switch (from) {
    case SPAWN_FROM_MAP:
        o->state = -1;
        o->y -= PIXELS(8);
        break;
    case SPAWN_IN_PUFF:
    default:
        o->state = 2;
        o->vy = 0x800;
        o->y -= PIXELS(8);
        hit = CollideMove16x32((Player *)o);
        o->vy = 0;
        if (hit & HIT_STUCK) {
            return 1;
        }
        ObjectFacePlayer(o);
        return 0;
    case SPAWN_CHILD:
        o->work30 = -75;
        o->timer = 1;
        o->state = 2;
        o->vy = -0x600;
        if (o->flags & OBJ_FACING_LEFT) {
            o->vx = -0xC0;
        } else {
            o->vx = 0xC0;
        }
        break;
    }
    return 0;
}

/* Variant of ShooterFishUpdate with other times and simpler pictures. Not used. */
void ShooterFishUpdateUnused(Object *o) {
    ShooterParams *params = kShooterParamsUnused;

    ShooterFishUpdateCommon(o, params);
    if (o->timer < 0) {
        if (o->flags & OBJ_ON_GROUND) {
            o->animFrame = ANIM_FRAME(6);
            if (o->timer < params->shotTime + 8) {
                o->animFrame = ANIM_FRAME(7);
            }
            if (o->timer < params->shotTime) {
                o->animFrame = ANIM_FRAME(8);
            }
        } else {
            o->animFrame = 0;
        }
    }
}

/* The fish no longer hangs in the air (work32); it flops on the floor after the stun. */
void DropFishUpdateStunned(Object *o) {
    o->timer = 0;
    o->work32 = 0;
    ObjectUpdateStunned(o);
}

/* PerchAddPoint without a result */
static inline void PerchAddPointVoidInline(int x, int y, int depth, int flags) {
    if (gPerchPointCount < PERCH_POINT_MAX) {
        gPerchPoints[gPerchPointCount].x = x;
        gPerchPoints[gPerchPointCount].y = y;
        gPerchPoints[gPerchPointCount].depth = depth;
        gPerchPoints[gPerchPointCount].flags = flags;
        gPerchPointCount++;
    }
}

/* Marker in the map: adds a free perch point. Refuses, so that no object is created. */
int PerchInitNear(Object *o) {
    o->y -= PIXELS(6);
    PerchAddPointVoidInline(o->x >> 8, o->y >> 8, 0, 0);
    return 1;
}

/* The same in the background. */
int PerchInitFar(Object *o) {
    o->y -= PIXELS(6);
    PerchAddPointVoidInline(o->x >> 8, o->y >> 8, -0x20, 0);
    return 1;
}
