#include "common.h"

typedef struct Obj {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u16 unk2;
    /* 0x04 */ int x;
    /* 0x08 */ int y;
    /* 0x0C */ int vx;
    /* 0x10 */ int vy;
    /* 0x14 */ int unk14;
    /* 0x18 */ int unk18;
    /* 0x1C */ short unk1C;
    /* 0x1E */ short unk1E;
    /* 0x20 */ short unk20;
    /* 0x22 */ short unk22;
    /* 0x24 */ short unk24;
    /* 0x26 */ short unk26;
    /* 0x28 */ short unk28;
    /* 0x2A */ short unk2A;
    /* 0x2C */ short unk2C;
    /* 0x2E */ short unk2E;
    /* 0x30 */ short unk30;
    /* 0x32 */ short unk32;
} Obj;

typedef struct {
    short x, y, unk4, unk6;
} Spark;

typedef struct {
    short unk0, unk2, unk4;
} ObjParam;

extern ObjParam kShooterParams[];
extern ObjParam kShooterParamsUnused[];
extern Spark gPerchPoints[];
short gPerchPointCount;

short ObjectFallAndMove(Obj *o);
short ObjectWalkTurnAtEdge(Obj *o, int a, int b, int c);
int CollideMove16x32(Obj *o);
int ObjectRandom(Obj *o);
u32 ObjectMoveBox4(Obj *o);
void ObjectApplyFloorFriction(Obj *o);
void ObjectKill(Obj *o);
void ObjectFacePlayer(Obj *o);
void ObjectDefMarkNeeded(short a);
void ObjectUpdateStunned(Obj *o);
void ObjectUpdateHooked(Obj *o, int b);
void ShooterFishUpdateCommon(Obj *o, ObjParam *p);
void BucketUpdateSpawn(Obj *o, short a, short b, short c, short d);

void BackpackUpdate(Obj *o) {
    o->unk1C = 0;
    ObjectApplyFloorFriction(o);
    if (ObjectFallAndMove(o)) {
        ObjectKill(o);
    }
}

int WalkFishInit(Obj *o, short arg) {
    int r;

    switch (arg) {
    case 0:
        o->unk2C = -1;
        o->y -= 0x800;
        break;
    case 1:
    default:
        o->unk2C = 1;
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
        o->unk2C = 3;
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

void WalkFishUpdate(Obj *o) {
    u16 old = o->flags;

    if (ObjectWalkTurnAtEdge(o, 0xF0, 0x30, 0x600) == 0) {
        if (!((o->flags ^ old) & 1)) {
            return;
        }
        if (o->unk2C < 0) {
            return;
        }
        if (--o->unk2C >= 0) {
            return;
        }
    }
    ObjectKill(o);
}

int ShooterFishInit(Obj *o, short arg) {
    int r;

    if (arg == 0) {
        ObjectDefMarkNeeded(o->unk22 + 1);
    }
    switch (arg) {
    case 0:
        o->unk2C = -1;
        o->y -= 0x800;
        break;
    case 1:
    default:
        o->unk2C = 1;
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
        o->unk2C = 3;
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

void ShooterFishUpdate(Obj *o) {
    ObjParam *p = kShooterParams;
    short d;

    ShooterFishUpdateCommon(o, p);
    if (o->unk2E < 0) {
        if (o->flags & 2) {
            if (o->unk2E < p->unk4 + 0x28) {
                d = o->unk2E - p->unk4;
                if (d < 0) {
                    goto big;
                }
                if (d & 8) {
                    o->unk1C = 0x700;
                    return;
                }
            }
            o->unk1C = 0x600;
            return;
        big:
            o->unk1C = 0x800;
        } else {
            o->unk1C = 0;
        }
    }
}

int PelletInit(Obj *o, short arg) {
    if (arg == 2) {
        o->vy = -0xC0;
        o->y -= 0x2000;
        if (o->flags & 1) {
            o->vx = -0x1C0;
            o->x -= 0xC00;
        } else {
            o->vx = 0x1C0;
            o->x += 0xC00;
        }
    }
    return 0;
}

void PelletUpdate(Obj *o) {
    u32 r;

    o->unk1C += 0x60;
    if (o->unk1C >= 0x300) {
        o->unk1C &= 0xFF;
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
        if (++o->unk2E >= 0x2D) {
            goto kill;
        }
    } else {
        o->unk2E = 0;
        o->vy = -(o->vy / 2) - 0x100;
        if (o->vy > -0x180) {
            o->vy = -0x180;
        }
    }
    if (++o->unk2C < 0xB4) {
        return;
    }
kill:
    ObjectKill(o);
}

int BucketInit(Obj *o, short arg) {
    if (arg == 0) {
        o->y -= 0x800;
        ObjectDefMarkNeeded(o->unk22 + 1);
    }
    return 0;
}

void SmallFishBucketUpdateHooked(Obj *o, int b) {
    ObjectUpdateHooked(o, b);
    o->unk2C++;
    BucketUpdateSpawn(o, 0xF0, 3, 0x14, 0);
}

void SmallFishBucketUpdate(Obj *o) {
    o->unk2C++;
    ObjectApplyFloorFriction(o);
    if (ObjectFallAndMove(o)) {
        ObjectKill(o);
    } else {
        BucketUpdateSpawn(o, 0xF0, 3, 0x14, 0);
    }
}

int SmallFishInit(Obj *o) {
    o->unk2C = 2;
    o->unk2E = 0;
    o->vy = -0x600;
    if (o->flags & 1) {
        o->vx = -0x100;
    } else {
        o->vx = 0x100;
    }
    return 0;
}

void SmallFishUpdateStunned(Obj *o) {
    o->unk2E = 0;
    ObjectUpdateStunned(o);
}

void FlyingFishBucketUpdateHooked(Obj *o, int b) {
    ObjectUpdateHooked(o, b);
    o->unk2C++;
    BucketUpdateSpawn(o, 0x12C, 3, 8, 1);
}

void FlyingFishBucketUpdate(Obj *o) {
    o->unk2C++;
    ObjectApplyFloorFriction(o);
    if (ObjectFallAndMove(o)) {
        ObjectKill(o);
    } else {
        BucketUpdateSpawn(o, 0x12C, 3, 8, 1);
    }
}

int FlyingFishInit(Obj *o) {
    o->vy = -0x600;
    if (o->flags & 1) {
        o->vx = -0x180;
    } else {
        o->vx = 0x180;
    }
    return 0;
}

int SnailInit(Obj *o, short arg) {
    if (arg == 0) {
        o->unk2C |= 0x80;
    } else {
        ObjectFacePlayer(o);
    }
    o->y += 0x200;
    o->unk2C |= 0x10;
    o->unk2C = (o->unk2C & ~7) | ((o->flags & 1) << 2);
    return 0;
}

void SnailUpdateStunned(Obj *o) {
    if (o->unk24) {
        ObjectUpdateStunned(o);
    } else {
        o->unk1C = 0;
        o->unk30 = 0;
        o->unk2C &= ~8;
    }
}

void PiranhaBucketUpdateHooked(Obj *o, int b) {
    ObjectUpdateHooked(o, b);
    o->unk2C++;
    BucketUpdateSpawn(o, 0xB4, 1, 0x10, 0);
}

void PiranhaBucketUpdate(Obj *o) {
    o->unk2C++;
    ObjectApplyFloorFriction(o);
    if (ObjectFallAndMove(o)) {
        ObjectKill(o);
    } else {
        BucketUpdateSpawn(o, 0xB4, 1, 0x10, 0);
    }
}

int PiranhaInit(Obj *o, short arg) {
    int r;

    switch (arg) {
    case 0:
        o->unk2C = -1;
        o->y -= 0x800;
        break;
    case 1:
    default:
        o->unk2C = 2;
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
        o->unk30 = -0x4B;
        o->unk2E = 1;
        o->unk2C = 2;
        o->vy = -0x600;
        if (o->flags & 1) {
            o->vx = -0xC0;
        } else {
            o->vx = 0xC0;
        }
        break;
    }
    return 0;
}

void ShooterFishUpdateUnused(Obj *o) {
    ObjParam *p = kShooterParamsUnused;

    ShooterFishUpdateCommon(o, p);
    if (o->unk2E < 0) {
        if (o->flags & 2) {
            o->unk1C = 0x600;
            if (o->unk2E < p->unk4 + 8) {
                o->unk1C = 0x700;
            }
            if (o->unk2E < p->unk4) {
                o->unk1C = 0x800;
            }
        } else {
            o->unk1C = 0;
        }
    }
}

void DropFishUpdateStunned(Obj *o) {
    o->unk2E = 0;
    o->unk32 = 0;
    ObjectUpdateStunned(o);
}

static inline void PerchAddPointVoidInline(int x, int y, int a, int b) {
    if (gPerchPointCount < 0x20) {
        gPerchPoints[gPerchPointCount].x = x;
        gPerchPoints[gPerchPointCount].y = y;
        gPerchPoints[gPerchPointCount].unk4 = a;
        gPerchPoints[gPerchPointCount].unk6 = b;
        gPerchPointCount++;
    }
}

int PerchInitNear(Obj *o) {
    o->y -= 0x600;
    PerchAddPointVoidInline(o->x >> 8, o->y >> 8, 0, 0);
    return 1;
}

int PerchInitFar(Obj *o) {
    o->y -= 0x600;
    PerchAddPointVoidInline(o->x >> 8, o->y >> 8, -0x20, 0);
    return 1;
}
