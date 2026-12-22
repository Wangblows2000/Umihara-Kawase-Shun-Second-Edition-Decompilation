#include "common.h"
#include "game/collision.h"
#include "game/enemy.h"
#include "game/object.h"

short gPerchPointCount;

int ObjectRandom(Object *o);

void BackpackUpdate(Object *o) {
    o->animFrame = 0;
    ObjectApplyFloorFriction(o);
    if (ObjectFallAndMove(o)) {
        ObjectKill(o);
    }
}

int WalkFishInit(Object *o, short arg) {
    int r;

    switch (arg) {
    case 0:
        o->state = -1;
        o->y -= 0x800;
        break;
    case 1:
    default:
        o->state = 1;
        o->vy = 0x800;
        o->y -= 0x800;
        r = CollideMove16x32(o);
        o->vy = 0;
        if (r & 1) {
            return 1;
        }
        ObjectFacePlayer(o);
        return 0;
    case 2:
        o->state = 3;
        o->vy = -0x800;
        o->y -= 0x1000;
        o->vx = (ObjectRandom(o) & 0x3FF) - 0x200;
        if (o->vx < 0) {
            o->flags |= 1;
        } else {
            o->flags &= ~1;
        }
        break;
    }
    return 0;
}

void WalkFishUpdate(Object *o) {
    u16 old = ((u16)o->flags);

    if (ObjectWalkTurnAtEdge(o, 0xF0, 0x30, 0x600) == 0) {
        if (!((((u16)o->flags) ^ old) & 1)) {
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

int ShooterFishInit(Object *o, short arg) {
    int r;

    if (arg == 0) {
        ObjectDefMarkNeeded(o->type + 1);
    }
    switch (arg) {
    case 0:
        o->state = -1;
        o->y -= 0x800;
        break;
    case 1:
    default:
        o->state = 1;
        o->vy = 0x800;
        o->y -= 0x800;
        r = CollideMove16x32(o);
        o->vy = 0;
        if (r & 1) {
            return 1;
        }
        ObjectFacePlayer(o);
        return 0;
    case 2:
        o->state = 3;
        o->vy = -0x800;
        o->y -= 0x1000;
        o->vx = (ObjectRandom(o) & 0x3FF) - 0x200;
        if (o->vx < 0) {
            o->flags |= 1;
        } else {
            o->flags &= ~1;
        }
        break;
    }
    return 0;
}

void ShooterFishUpdate(Object *o) {
    ShooterParams *p = kShooterParams;
    short d;

    ShooterFishUpdateCommon(o, p);
    if (o->timer < 0) {
        if (((u16)o->flags) & 2) {
            if (o->timer < p->shotTime + 0x28) {
                d = o->timer - p->shotTime;
                if (d < 0) {
                    goto big;
                }
                if (d & 8) {
                    o->animFrame = 0x700;
                    return;
                }
            }
            o->animFrame = 0x600;
            return;
        big:
            o->animFrame = 0x800;
        } else {
            o->animFrame = 0;
        }
    }
}

int PelletInit(Object *o, short arg) {
    if (arg == 2) {
        o->vy = -0xC0;
        o->y -= 0x2000;
        if (((u16)o->flags) & 1) {
            o->vx = -0x1C0;
            o->x -= 0xC00;
        } else {
            o->vx = 0x1C0;
            o->x += 0xC00;
        }
    }
    return 0;
}

void PelletUpdate(Object *o) {
    u32 r;

    o->animFrame += 0x60;
    if (o->animFrame >= 0x300) {
        o->animFrame &= 0xFF;
    }
    o->vy += 0x40;
    if (o->vy > 0x400) {
        o->vy = 0x400;
    }
    r = ObjectMoveBox4(o);
    if (r & 0x3001) {
        goto kill;
    }
    if (!(r & 0x8000)) {
        if (++o->timer >= 0x2D) {
            goto kill;
        }
    } else {
        o->timer = 0;
        o->vy = -(o->vy / 2) - 0x100;
        if (o->vy > -0x180) {
            o->vy = -0x180;
        }
    }
    if (++o->state < 0xB4) {
        return;
    }
kill:
    ObjectKill(o);
}

int BucketInit(Object *o, short arg) {
    if (arg == 0) {
        o->y -= 0x800;
        ObjectDefMarkNeeded(o->type + 1);
    }
    return 0;
}

void SmallFishBucketUpdateHooked(Object *o, int b) {
    ObjectUpdateHooked(o, b);
    o->state++;
    BucketUpdateSpawn(o, 0xF0, 3, 0x14, 0);
}

void SmallFishBucketUpdate(Object *o) {
    o->state++;
    ObjectApplyFloorFriction(o);
    if (ObjectFallAndMove(o)) {
        ObjectKill(o);
    } else {
        BucketUpdateSpawn(o, 0xF0, 3, 0x14, 0);
    }
}

int SmallFishInit(Object *o) {
    o->state = 2;
    o->timer = 0;
    o->vy = -0x600;
    if (((u16)o->flags) & 1) {
        o->vx = -0x100;
    } else {
        o->vx = 0x100;
    }
    return 0;
}

void SmallFishUpdateStunned(Object *o) {
    o->timer = 0;
    ObjectUpdateStunned(o);
}

void FlyingFishBucketUpdateHooked(Object *o, int b) {
    ObjectUpdateHooked(o, b);
    o->state++;
    BucketUpdateSpawn(o, 0x12C, 3, 8, 1);
}

void FlyingFishBucketUpdate(Object *o) {
    o->state++;
    ObjectApplyFloorFriction(o);
    if (ObjectFallAndMove(o)) {
        ObjectKill(o);
    } else {
        BucketUpdateSpawn(o, 0x12C, 3, 8, 1);
    }
}

int FlyingFishInit(Object *o) {
    o->vy = -0x600;
    if (((u16)o->flags) & 1) {
        o->vx = -0x180;
    } else {
        o->vx = 0x180;
    }
    return 0;
}

int SnailInit(Object *o, short arg) {
    if (arg == 0) {
        o->state |= 0x80;
    } else {
        ObjectFacePlayer(o);
    }
    o->y += 0x200;
    o->state |= 0x10;
    o->state = (o->state & ~7) | ((((u16)o->flags) & 1) << 2);
    return 0;
}

void SnailUpdateStunned(Object *o) {
    if (o->hookState) {
        ObjectUpdateStunned(o);
    } else {
        o->animFrame = 0;
        o->work30 = 0;
        o->state &= ~8;
    }
}

void PiranhaBucketUpdateHooked(Object *o, int b) {
    ObjectUpdateHooked(o, b);
    o->state++;
    BucketUpdateSpawn(o, 0xB4, 1, 0x10, 0);
}

void PiranhaBucketUpdate(Object *o) {
    o->state++;
    ObjectApplyFloorFriction(o);
    if (ObjectFallAndMove(o)) {
        ObjectKill(o);
    } else {
        BucketUpdateSpawn(o, 0xB4, 1, 0x10, 0);
    }
}

int PiranhaInit(Object *o, short arg) {
    int r;

    switch (arg) {
    case 0:
        o->state = -1;
        o->y -= 0x800;
        break;
    case 1:
    default:
        o->state = 2;
        o->vy = 0x800;
        o->y -= 0x800;
        r = CollideMove16x32(o);
        o->vy = 0;
        if (r & 1) {
            return 1;
        }
        ObjectFacePlayer(o);
        return 0;
    case 2:
        o->work30 = -0x4B;
        o->timer = 1;
        o->state = 2;
        o->vy = -0x600;
        if (((u16)o->flags) & 1) {
            o->vx = -0xC0;
        } else {
            o->vx = 0xC0;
        }
        break;
    }
    return 0;
}

void ShooterFishUpdateUnused(Object *o) {
    ShooterParams *p = kShooterParamsUnused;

    ShooterFishUpdateCommon(o, p);
    if (o->timer < 0) {
        if (((u16)o->flags) & 2) {
            o->animFrame = 0x600;
            if (o->timer < p->shotTime + 8) {
                o->animFrame = 0x700;
            }
            if (o->timer < p->shotTime) {
                o->animFrame = 0x800;
            }
        } else {
            o->animFrame = 0;
        }
    }
}

void DropFishUpdateStunned(Object *o) {
    o->timer = 0;
    o->work32 = 0;
    ObjectUpdateStunned(o);
}

static inline void PerchAddPointVoidInline(int x, int y, int a, int b) {
    if (gPerchPointCount < 0x20) {
        gPerchPoints[gPerchPointCount].x = x;
        gPerchPoints[gPerchPointCount].y = y;
        gPerchPoints[gPerchPointCount].depth = a;
        gPerchPoints[gPerchPointCount].flags = b;
        gPerchPointCount++;
    }
}

int PerchInitNear(Object *o) {
    o->y -= 0x600;
    PerchAddPointVoidInline(o->x >> 8, o->y >> 8, 0, 0);
    return 1;
}

int PerchInitFar(Object *o) {
    o->y -= 0x600;
    PerchAddPointVoidInline(o->x >> 8, o->y >> 8, -0x20, 0);
    return 1;
}
