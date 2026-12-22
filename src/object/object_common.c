#include "common.h"
#include "game/collision.h"
#include "game/gimmick.h"
#include "game/map.h"
#include "game/object.h"
#include "game/player.h"
#include "game/sound.h"
#include "game/stage.h"
#include "game/util.h"

short gEnemyLoad;

void ObjectIgnoreStun(Object *o) {
    o->hookState = 0;
    if (!(o->flags & 0x80)) {
        o->def->update(o);
    }
}

void ObjectUpdateStunned(Object *o) {
    ObjectApplyFloorFriction(o);
    if (ObjectFallAndMove(o)) {
        ObjectKill(o);
    }
}

void ObjectUpdateHooked(int a, int b) {
    ObjectMoveHooked(a, b, (short)ObjectPullByRope(a, b));
}

void ObjectMoveHookedNoPull(int a, int b) {
    ObjectMoveHooked(a, b, 0);
}

void EnemyLoadAddType(short id) {
    short i;

    for (i = 0; i < 3; i++) {
        if (gStageDefs[gStageIndex].enemyTypes[i] == id) {
            gEnemyLoad += gStageDefs[gStageIndex].spawnWeights[i];
            return;
        }
    }
}

void EnemyLoadAdd(Object *o) {
    short i;

    for (i = 0; i < 3; i++) {
        if (gStageDefs[gStageIndex].enemyTypes[i] == o->type) {
            gEnemyLoad += gStageDefs[gStageIndex].spawnWeights[i];
            return;
        }
    }
}

void ObjectInitFromDef(Object *o, short idx) {
    ObjectDef *def = &gObjectDefs[idx];

    o->vy = 0;
    o->vx = 0;
    o->halfWidth = ((u16)def->halfWidth);
    o->halfHeight = ((u16)def->halfHeight);
    o->boxOffsetY = ((u16)def->boxOffsetY);
    o->animFrame = 0;
    o->type = idx;
    o->def = def;
    o->hookState = 0;
    o->state = o->timer = o->work30 = o->work32 = 0;
}

void ObjectDrawNothing(void) {
}

void ObjectTouchKillPlayer(int a, int b) {
    PlayerStartDeath(b, 0);
}

void ObjectUpdateNothing(void) {
}

int ObjectInitNothing(void) {
    return 0;
}

void ObjectApplyFloorFriction(Object *o) {
    int d;
    int target;
    int step;
    u16 f;

    if (!(o->flags & 2)) {
        return;
    }
    f = gTileAttrFlags[o->floorAttr];
    if (f & 1) {
        if (!(f & 8)) {
            d = o->vx + kSlipperySlopeAccel[(o->flags & 0xF00) >> 8];
            if ((unsigned)(d + 0x500) <= 0xA00) {
                o->vx = d;
            }
        }
        step = 4;
    } else {
        step = 0x20;
    }
    target = gTileAttrBeltSpeed[o->floorAttr];
    d = o->vx - target;
    if (d != 0) {
        if (o->vx > 0) {
            d -= step;
            if (d < 0) {
                d = 0;
            }
        } else {
            d += step;
            if (d > 0) {
                d = 0;
            }
        }
        o->vx = d + target;
    }
}

short ObjectWalkTurnAtEdge(Object *o, short a1, short a2, short a3) {
    int r;

    if (o->flags & 2) {
        o->animFrame += a2;
        if (o->animFrame >= a3) {
            o->animFrame &= 0xFF;
        }
        if (o->flags & 1) {
            o->vx = -a1;
        } else {
            o->vx = a1;
        }
    }
    o->vy += 0x48;
    if (o->vy > 0x600) {
        o->vy = 0x600;
    }
    r = o->def->move(o);
    if (r & 1) {
        return 1;
    }
    if ((r & 0x8000) && o->vy >= 0) {
        o->vy = 0x48;
        o->flags |= 2;
        o->y = (o->y & ~0xFF) | 0xC0;
        if (r & 0x2000) {
            o->flags &= ~1;
        }
        if (r & 0x1000) {
            o->flags |= 1;
        }
        if (o->work32) {
            o->work32--;
        } else if (o->flags & 1) {
            if (!MapTestPoint((short)((o->x >> 8) - 8), (short)((o->y >> 8) + 0x16))) {
                o->work32 = 4;
                o->flags &= ~1;
            }
        } else {
            if (!MapTestPoint((short)((o->x >> 8) + 7), (short)((o->y >> 8) + 0x16))) {
                o->work32 = 4;
                o->flags |= 1;
            }
        }
    } else {
        o->flags &= ~2;
    }
    if (r & 0x4000) {
        o->vy = 0;
    }
    if (r & 0x3000) {
        o->vx = 0;
    }
    return 0;
}

void ObjectClampVelocity(Object *o) {
    if (o->vx > 0x600) {
        o->vx = 0x600;
    }
    if (o->vx < -0x600) {
        o->vx = -0x600;
    }
    if (o->vy > 0x600) {
        o->vy = 0x600;
    }
    if (o->vy < -0x600) {
        o->vy = -0x600;
    }
}

short ObjectFallAndMove(Object *o) {
    o->vy += 0x48;
    if (o->vy > 0x600) {
        o->vy = 0x600;
    }
    return ObjectMoveAndLand(o);
}

short ObjectMoveAndLand(Object *o) {
    int r = o->def->move(o);

    if (r & 1) {
        return 1;
    }
    if ((r & 0x8000) && o->vy >= 0) {
        o->vy = 0x48;
        o->flags |= 2;
        o->y |= 0xFF;
    } else {
        o->flags &= ~2;
    }
    if (r & 0x4000) {
        o->vy = 0;
    }
    if (r & 0x3000) {
        o->vx = 0;
    }
    return 0;
}

void ObjectVanish(Object *o) {
    if (o->hookState) {
        o->hookState = 0;
        SoundPlaySe(0xD);
    }
    EnemyLoadRemove(o);
    o->flags = 0;
}

void ObjectKill(Object *o) {
    EnemyLoadRemove(o);
    o->type = 6;
    o->def = &gObjectDefPuff;
    o->flags = -0x5000;
    o->animFrame = 0;
    o->work32 = 0;
    o->work30 = 0;
    if ((gPlayer.hookTarget & 0xF000) == 0x1000 && o == &gObjects[gPlayer.hookTarget]) {
        gPlayer.ropeState &= 0x9FFF;
    }
    if (o->hookState) {
        o->hookState = 0;
        SoundPlaySe(0xD);
    }
}

short ObjectWalkTurnAtWall(Object *o, short a1, short a2, short a3) {
    int r;

    o->animFrame += a2;
    if (o->animFrame >= a3) {
        o->animFrame &= 0xFF;
    }
    if (o->flags & 2) {
        if (o->flags & 1) {
            o->vx = -a1;
        } else {
            o->vx = a1;
        }
    }
    o->vy += 0x48;
    if (o->vy > 0x600) {
        o->vy = 0x600;
    }
    r = o->def->move(o);
    if (r & 1) {
        return 1;
    }
    if ((r & 0x8000) && o->vy >= 0) {
        o->flags |= 2;
        o->vy = 0x48;
        if (r & 0x2000) {
            o->flags &= ~1;
        }
        if (r & 0x1000) {
            o->flags |= 1;
        }
    } else {
        o->flags &= ~2;
    }
    if (r & 0x4000) {
        o->vy = 0;
    }
    if (r & 0x3000) {
        o->vx = 0;
    }
    return 0;
}

void ObjectFacePlayer(Object *o) {
    if (o->x >= gPlayer.x) {
        o->flags |= 1;
    } else {
        o->flags &= ~1;
    }
}

short ObjectRandom(void) {
    return RandomNext();
}

short ObjectNoise(Object *o, int a1) {
    return MathNestedSine((short)(((o - gObjects) * 16 + a1) * 16), kObjectNoiseParams);
}

void ObjectSplashAtWater(Object *o, int a1, int a2) {
    if (!(((unsigned short)gStageFlags) & 0x100)) {
        if ((((short)(o->y >> 8) - gWaterLevel) ^ ((short)(a1 >> 8) - gPrevWaterLevel)) & 0x8000) {
            if (ObjectSpawn(o->x, o->y, (short)(a2 + 2), 0, 3)) {
                SoundPlaySe((short)(a2 + 0x16));
            }
        }
    }
}

void ObjectSplashByDef(Object *o, int a1) {
    short v = o->def->splashKind;

    if (v && !(((unsigned short)gStageFlags) & 0x100)) {
        if ((((short)(o->y >> 8) - gWaterLevel) ^ ((short)(a1 >> 8) - gPrevWaterLevel)) & 0x8000) {
            if (ObjectSpawn(o->x, o->y, (short)(v + 2), 0, 3)) {
                SoundPlaySe((short)(v + 0x16));
            }
        }
    }
}
