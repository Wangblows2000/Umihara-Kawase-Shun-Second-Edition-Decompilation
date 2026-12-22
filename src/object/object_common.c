/* Callbacks that many object types share, and the parts of which callbacks are
   made: gravity, friction, walking, removal, splashes. */
#include "common.h"
#include "game/collision.h"
#include "game/gimmick.h"
#include "game/map.h"
#include "game/object.h"
#include "game/player.h"
#include "game/sound.h"
#include "game/stage.h"
#include "game/util.h"

/* Sound of a splash: + ObjectDef.splashKind (1-3) */
#define SPLASH_SOUND_BASE (SE_SPLASH_SMALL - 1)

/* Defined here: reached through $gp */
short gEnemyLoad;

/* updateStunned of objects that cannot be stunned. */
void ObjectIgnoreStun(Object *o) {
    o->hookState = 0;
    if (!(o->flags & OBJ_NO_UPDATE)) {
        o->def->update(o);
    }
}

/* updateStunned of most types: slides and falls until the stun is over. */
void ObjectUpdateStunned(Object *o) {
    ObjectApplyFloorFriction(o);
    if (ObjectFallAndMove(o)) {
        ObjectKill(o);
    }
}

/* updateHooked of most types: the line pulls the object. */
void ObjectUpdateHooked(Object *o, Player *player) {
    ObjectMoveHooked(o, player, ObjectPullByRope(o, player));
}

/* Moves a hooked object by its own speed only; the player feels its full pull. */
void ObjectMoveHookedNoPull(Object *o, Player *player) {
    ObjectMoveHooked(o, player, 0);
}

/* Adds the weight of a type to gEnemyLoad when the stage spawns this type. Not called. */
void EnemyLoadAddType(short type) {
    short i;

    for (i = 0; i < STAGE_ENEMY_TYPE_COUNT; i++) {
        if (gStageDefs[gStageIndex].enemyTypes[i] == type) {
            gEnemyLoad += gStageDefs[gStageIndex].spawnWeights[i];
            return;
        }
    }
}

/* The same for the type of an object. Not called: the spawn functions have copies of it. */
void EnemyLoadAdd(Object *o) {
    short i;

    for (i = 0; i < STAGE_ENEMY_TYPE_COUNT; i++) {
        if (gStageDefs[gStageIndex].enemyTypes[i] == o->type) {
            gEnemyLoad += gStageDefs[gStageIndex].spawnWeights[i];
            return;
        }
    }
}

/* Sets up an object of a type; flags and position stay as they are.
   Not called: the spawn functions have copies of it. */
void ObjectInitFromDef(Object *o, short type) {
    ObjectDef *def = &gObjectDefs[type];

    o->vy = 0;
    o->vx = 0;
    o->halfWidth = def->halfWidth;
    o->halfHeight = def->halfHeight;
    o->boxOffsetY = def->boxOffsetY;
    o->animFrame = 0;
    o->type = type;
    o->def = def;
    o->hookState = 0;
    o->state = o->timer = o->work30 = o->work32 = 0;
}

void ObjectDrawNothing(void) {
}

/* touchPlayer of the deadly types. */
void ObjectTouchKillPlayer(Object *o, Player *player) {
    PlayerStartDeath(player, DEATH_BY_ENEMY);
}

void ObjectUpdateNothing(void) {
}

int ObjectInitNothing(void) {
    return 0;
}

/* On the ground: brings vx towards the speed of the floor (conveyor belt). On a
   slippery floor the friction is weak and a slope accelerates the object. */
void ObjectApplyFloorFriction(Object *o) {
    int vx;
    int beltSpeed;
    int step;
    u16 attrFlags;

    if (!(o->flags & OBJ_ON_GROUND)) {
        return;
    }
    attrFlags = gTileAttrFlags[o->floorAttr];
    if (attrFlags & TILE_ATTR_SLIPPERY) {
        if (!(attrFlags & 8)) { /* flag 8 is never set */
            vx = o->vx + kSlipperySlopeAccel[(o->flags & OBJ_SLOPE_MASK) >> 8];
            if (WITHIN(vx, 0x500)) {
                o->vx = vx;
            }
        }
        step = 4;
    } else {
        step = 0x20;
    }
    beltSpeed = gTileAttrBeltSpeed[o->floorAttr];
    vx = o->vx - beltSpeed;
    if (vx != 0) {
        if (o->vx > 0) {
            vx -= step;
            if (vx < 0) {
                vx = 0;
            }
        } else {
            vx += step;
            if (vx > 0) {
                vx = 0;
            }
        }
        o->vx = vx + beltSpeed;
    }
}

/* Walks with the given speed and animation (step per frame, end of the cycle), falls
   with gravity, turns at walls and at the edge of the floor. Returns 1 when the object is stuck. */
short ObjectWalkTurnAtEdge(Object *o, short speed, short animStep, short animEnd) {
    int hit;

    if (o->flags & OBJ_ON_GROUND) {
        o->animFrame += animStep;
        if (o->animFrame >= animEnd) {
            o->animFrame &= 0xFF;
        }
        if (o->flags & OBJ_FACING_LEFT) {
            o->vx = -speed;
        } else {
            o->vx = speed;
        }
    }
    o->vy += OBJECT_GRAVITY;
    if (o->vy > OBJECT_MAX_SPEED) {
        o->vy = OBJECT_MAX_SPEED;
    }
    hit = o->def->move(o);
    if (hit & HIT_STUCK) {
        return 1;
    }
    if ((hit & HIT_FLOOR) && o->vy >= 0) {
        o->vy = OBJECT_GRAVITY;
        o->flags |= OBJ_ON_GROUND;
        o->y = (o->y & ~0xFF) | 0xC0;
        if (hit & HIT_WALL_LEFT) {
            o->flags &= ~OBJ_FACING_LEFT;
        }
        if (hit & HIT_WALL_RIGHT) {
            o->flags |= OBJ_FACING_LEFT;
        }
        /* edge: no floor below the front foot; work32: frames until the next test */
        if (o->work32) {
            o->work32--;
        } else if (o->flags & OBJ_FACING_LEFT) {
            if (!MapTestPoint((o->x >> 8) - 8, (o->y >> 8) + 0x16)) {
                o->work32 = 4;
                o->flags &= ~OBJ_FACING_LEFT;
            }
        } else {
            if (!MapTestPoint((o->x >> 8) + 7, (o->y >> 8) + 0x16)) {
                o->work32 = 4;
                o->flags |= OBJ_FACING_LEFT;
            }
        }
    } else {
        o->flags &= ~OBJ_ON_GROUND;
    }
    if (hit & HIT_CEILING) {
        o->vy = 0;
    }
    if (hit & HIT_WALLS) {
        o->vx = 0;
    }
    return 0;
}

void ObjectClampVelocity(Object *o) {
    if (o->vx > OBJECT_MAX_SPEED) {
        o->vx = OBJECT_MAX_SPEED;
    }
    if (o->vx < -OBJECT_MAX_SPEED) {
        o->vx = -OBJECT_MAX_SPEED;
    }
    if (o->vy > OBJECT_MAX_SPEED) {
        o->vy = OBJECT_MAX_SPEED;
    }
    if (o->vy < -OBJECT_MAX_SPEED) {
        o->vy = -OBJECT_MAX_SPEED;
    }
}

/* Gravity, then ObjectMoveAndLand. Returns 1 when the object is stuck. */
short ObjectFallAndMove(Object *o) {
    o->vy += OBJECT_GRAVITY;
    if (o->vy > OBJECT_MAX_SPEED) {
        o->vy = OBJECT_MAX_SPEED;
    }
    return ObjectMoveAndLand(o);
}

/* Moves by the speed, sets OBJ_ON_GROUND and stops at floor, ceiling and walls.
   Returns 1 when the object is stuck. */
short ObjectMoveAndLand(Object *o) {
    int hit = o->def->move(o);

    if (hit & HIT_STUCK) {
        return 1;
    }
    if ((hit & HIT_FLOOR) && o->vy >= 0) {
        o->vy = OBJECT_GRAVITY;
        o->flags |= OBJ_ON_GROUND;
        o->y |= 0xFF;
    } else {
        o->flags &= ~OBJ_ON_GROUND;
    }
    if (hit & HIT_CEILING) {
        o->vy = 0;
    }
    if (hit & HIT_WALLS) {
        o->vx = 0;
    }
    return 0;
}

/* Frees the slot without a puff: effects at the end of their animation, objects that
   left the map. */
void ObjectVanish(Object *o) {
    if (o->hookState) {
        o->hookState = 0;
        SoundPlaySe(SE_STUN_STOP);
    }
    EnemyLoadRemove(o);
    o->flags = 0;
}

/* Turns the object into a puff of smoke in which nothing appears. The line is meant to let go of it, but the
   test never matches (see ROPE_TARGET_OBJECT). */
void ObjectKill(Object *o) {
    EnemyLoadRemove(o);
    o->type = OBJ_TYPE_PUFF;
    o->def = &gObjectDefPuff;
    o->flags = OBJ_ACTIVE | OBJ_NO_TOUCH | OBJ_NO_HOOK;
    o->animFrame = 0;
    o->work32 = 0;
    o->work30 = 0;
    if ((gPlayer.hookTarget & 0xF000) == ROPE_TARGET_OBJECT && o == &gObjects[gPlayer.hookTarget]) {
        gPlayer.ropeState &= ~(ROPE_HOOKED | ROPE_FLYING);
    }
    if (o->hookState) {
        o->hookState = 0;
        SoundPlaySe(SE_STUN_STOP);
    }
}

/* As ObjectWalkTurnAtEdge, but turns only at walls, walks off edges and plays its
   animation also in the air. */
short ObjectWalkTurnAtWall(Object *o, short speed, short animStep, short animEnd) {
    int hit;

    o->animFrame += animStep;
    if (o->animFrame >= animEnd) {
        o->animFrame &= 0xFF;
    }
    if (o->flags & OBJ_ON_GROUND) {
        if (o->flags & OBJ_FACING_LEFT) {
            o->vx = -speed;
        } else {
            o->vx = speed;
        }
    }
    o->vy += OBJECT_GRAVITY;
    if (o->vy > OBJECT_MAX_SPEED) {
        o->vy = OBJECT_MAX_SPEED;
    }
    hit = o->def->move(o);
    if (hit & HIT_STUCK) {
        return 1;
    }
    if ((hit & HIT_FLOOR) && o->vy >= 0) {
        o->flags |= OBJ_ON_GROUND;
        o->vy = OBJECT_GRAVITY;
        if (hit & HIT_WALL_LEFT) {
            o->flags &= ~OBJ_FACING_LEFT;
        }
        if (hit & HIT_WALL_RIGHT) {
            o->flags |= OBJ_FACING_LEFT;
        }
    } else {
        o->flags &= ~OBJ_ON_GROUND;
    }
    if (hit & HIT_CEILING) {
        o->vy = 0;
    }
    if (hit & HIT_WALLS) {
        o->vx = 0;
    }
    return 0;
}

void ObjectFacePlayer(Object *o) {
    if (o->x >= gPlayer.x) {
        o->flags |= OBJ_FACING_LEFT;
    } else {
        o->flags &= ~OBJ_FACING_LEFT;
    }
}

short ObjectRandom(void) {
    return RandomNext();
}

/* Smooth noise over the time, different for each slot of gObjects. */
short ObjectNoise(Object *o, int time) {
    return MathNestedSine(((o - gObjects) * 16 + time) * 16, kObjectNoiseParams);
}

/* Starts a splash with its sound when the object crossed the water surface since the
   last frame. oldY: Object.y before the move; splashKind: 1-3. Not in lesson replays. */
void ObjectSplashAtWater(Object *o, int oldY, int splashKind) {
    if (!(gStageFlags & STAGE_FLAG_LESSON)) {
        /* the signs of both heights above the surface differ */
        if ((((short)(o->y >> 8) - gWaterLevel) ^ ((short)(oldY >> 8) - gPrevWaterLevel)) & 0x8000) {
            if (ObjectSpawn(o->x, o->y, OBJ_TYPE_SPLASH_FIRST + splashKind, 0, SPAWN_ATTACHED)) {
                SoundPlaySe(SPLASH_SOUND_BASE + splashKind);
            }
        }
    }
}

/* The same with the splash of the object type. */
void ObjectSplashByDef(Object *o, int oldY) {
    short splashKind = o->def->splashKind;

    if (splashKind && !(gStageFlags & STAGE_FLAG_LESSON)) {
        if ((((short)(o->y >> 8) - gWaterLevel) ^ ((short)(oldY >> 8) - gPrevWaterLevel)) & 0x8000) {
            if (ObjectSpawn(o->x, o->y, OBJ_TYPE_SPLASH_FIRST + splashKind, 0, SPAWN_ATTACHED)) {
                SoundPlaySe(SPLASH_SOUND_BASE + splashKind);
            }
        }
    }
}
