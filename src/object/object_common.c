#include "common.h"

typedef struct ObjDef ObjDef;
typedef struct Obj Obj;

struct ObjDef {
    u8 pad0[0x8];
    void (*unk8)(Obj *);
    u8 padC[0x8];
    int (*unk14)(Obj *);
    u8 pad18[0x16];
    u16 unk2E;
    u16 unk30;
    u16 unk32;
    u8 pad34[0x6];
    s16 unk3A;
}; /* 0x3C */

struct Obj {
    s16 unk0;
    u16 pad2;
    int unk4;
    int unk8;
    int unkC;
    int unk10;
    u16 unk14;
    u16 unk16;
    u16 unk18;
    s16 unk1A;
    s16 unk1C;
    u16 pad1E[2];
    s16 unk22;
    s16 unk24;
    u16 pad26;
    ObjDef *unk28;
    s16 unk2C;
    s16 unk2E;
    s16 unk30;
    s16 unk32;
}; /* 0x34 */

typedef struct {
    u8 pad0[0xB];
    u8 unkB[3];
    u8 padE[3];
    u8 unk11[3];
    u8 pad14[0x14];
} StageItem; /* 0x28 */

typedef struct {
    u8 pad0[0x4];
    int unk4;
    u8 pad8[0x64];
    u16 unk6C;
    u8 pad6E[0xE];
    s16 unk7C;
} D_80081430_t;

short gEnemyLoad;
extern short gStageIndex;
extern StageItem gStageDefs[];
extern ObjDef gObjectDefs[];
extern ObjDef gObjectDefPuff;
extern D_80081430_t gPlayer;
extern Obj gObjects[];
extern u16 gTileAttrFlags[];
extern s16 gTileAttrBeltSpeed[];
extern s16 kSlipperySlopeAccel[];
extern u16 gStageFlags;
extern s16 gWaterLevel;
extern s16 gPrevWaterLevel;
extern char kObjectNoiseParams[];

short MapTestPoint(short, short);
short ObjectFallAndMove(Obj *o);
short ObjectMoveAndLand(Obj *o);
void ObjectApplyFloorFriction(Obj *o);
void ObjectKill(Obj *o);

void ObjectIgnoreStun(Obj *o) {
    o->unk24 = 0;
    if (!(o->unk0 & 0x80)) {
        o->unk28->unk8(o);
    }
}

void ObjectUpdateStunned(Obj *o) {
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
        if (gStageDefs[gStageIndex].unkB[i] == id) {
            gEnemyLoad += gStageDefs[gStageIndex].unk11[i];
            return;
        }
    }
}

void EnemyLoadAdd(Obj *o) {
    short i;

    for (i = 0; i < 3; i++) {
        if (gStageDefs[gStageIndex].unkB[i] == o->unk22) {
            gEnemyLoad += gStageDefs[gStageIndex].unk11[i];
            return;
        }
    }
}

void ObjectInitFromDef(Obj *o, short idx) {
    ObjDef *def = &gObjectDefs[idx];

    o->unk10 = 0;
    o->unkC = 0;
    o->unk14 = def->unk2E;
    o->unk16 = def->unk30;
    o->unk18 = def->unk32;
    o->unk1C = 0;
    o->unk22 = idx;
    o->unk28 = def;
    o->unk24 = 0;
    o->unk2C = o->unk2E = o->unk30 = o->unk32 = 0;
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

void ObjectApplyFloorFriction(Obj *o) {
    int d;
    int target;
    int step;
    u16 f;

    if (!(o->unk0 & 2)) {
        return;
    }
    f = gTileAttrFlags[o->unk1A];
    if (f & 1) {
        if (!(f & 8)) {
            d = o->unkC + kSlipperySlopeAccel[(o->unk0 & 0xF00) >> 8];
            if ((unsigned)(d + 0x500) <= 0xA00) {
                o->unkC = d;
            }
        }
        step = 4;
    } else {
        step = 0x20;
    }
    target = gTileAttrBeltSpeed[o->unk1A];
    d = o->unkC - target;
    if (d != 0) {
        if (o->unkC > 0) {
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
        o->unkC = d + target;
    }
}

short ObjectWalkTurnAtEdge(Obj *o, short a1, short a2, short a3) {
    int r;

    if (o->unk0 & 2) {
        o->unk1C += a2;
        if (o->unk1C >= a3) {
            o->unk1C &= 0xFF;
        }
        if (o->unk0 & 1) {
            o->unkC = -a1;
        } else {
            o->unkC = a1;
        }
    }
    o->unk10 += 0x48;
    if (o->unk10 > 0x600) {
        o->unk10 = 0x600;
    }
    r = o->unk28->unk14(o);
    if (r & 1) {
        return 1;
    }
    if ((r & 0x8000) && o->unk10 >= 0) {
        o->unk10 = 0x48;
        o->unk0 |= 2;
        o->unk8 = (o->unk8 & ~0xFF) | 0xC0;
        if (r & 0x2000) {
            o->unk0 &= ~1;
        }
        if (r & 0x1000) {
            o->unk0 |= 1;
        }
        if (o->unk32) {
            o->unk32--;
        } else if (o->unk0 & 1) {
            if (!MapTestPoint((short)((o->unk4 >> 8) - 8), (short)((o->unk8 >> 8) + 0x16))) {
                o->unk32 = 4;
                o->unk0 &= ~1;
            }
        } else {
            if (!MapTestPoint((short)((o->unk4 >> 8) + 7), (short)((o->unk8 >> 8) + 0x16))) {
                o->unk32 = 4;
                o->unk0 |= 1;
            }
        }
    } else {
        o->unk0 &= ~2;
    }
    if (r & 0x4000) {
        o->unk10 = 0;
    }
    if (r & 0x3000) {
        o->unkC = 0;
    }
    return 0;
}

void ObjectClampVelocity(Obj *o) {
    if (o->unkC > 0x600) {
        o->unkC = 0x600;
    }
    if (o->unkC < -0x600) {
        o->unkC = -0x600;
    }
    if (o->unk10 > 0x600) {
        o->unk10 = 0x600;
    }
    if (o->unk10 < -0x600) {
        o->unk10 = -0x600;
    }
}

short ObjectFallAndMove(Obj *o) {
    o->unk10 += 0x48;
    if (o->unk10 > 0x600) {
        o->unk10 = 0x600;
    }
    return ObjectMoveAndLand(o);
}

short ObjectMoveAndLand(Obj *o) {
    int r = o->unk28->unk14(o);

    if (r & 1) {
        return 1;
    }
    if ((r & 0x8000) && o->unk10 >= 0) {
        o->unk10 = 0x48;
        o->unk0 |= 2;
        o->unk8 |= 0xFF;
    } else {
        o->unk0 &= ~2;
    }
    if (r & 0x4000) {
        o->unk10 = 0;
    }
    if (r & 0x3000) {
        o->unkC = 0;
    }
    return 0;
}

void ObjectVanish(Obj *o) {
    if (o->unk24) {
        o->unk24 = 0;
        SoundPlaySe(0xD);
    }
    EnemyLoadRemove(o);
    o->unk0 = 0;
}

void ObjectKill(Obj *o) {
    EnemyLoadRemove(o);
    o->unk22 = 6;
    o->unk28 = &gObjectDefPuff;
    o->unk0 = -0x5000;
    o->unk1C = 0;
    o->unk32 = 0;
    o->unk30 = 0;
    if ((gPlayer.unk7C & 0xF000) == 0x1000 && o == &gObjects[gPlayer.unk7C]) {
        gPlayer.unk6C &= 0x9FFF;
    }
    if (o->unk24) {
        o->unk24 = 0;
        SoundPlaySe(0xD);
    }
}

short ObjectWalkTurnAtWall(Obj *o, short a1, short a2, short a3) {
    int r;

    o->unk1C += a2;
    if (o->unk1C >= a3) {
        o->unk1C &= 0xFF;
    }
    if (o->unk0 & 2) {
        if (o->unk0 & 1) {
            o->unkC = -a1;
        } else {
            o->unkC = a1;
        }
    }
    o->unk10 += 0x48;
    if (o->unk10 > 0x600) {
        o->unk10 = 0x600;
    }
    r = o->unk28->unk14(o);
    if (r & 1) {
        return 1;
    }
    if ((r & 0x8000) && o->unk10 >= 0) {
        o->unk0 |= 2;
        o->unk10 = 0x48;
        if (r & 0x2000) {
            o->unk0 &= ~1;
        }
        if (r & 0x1000) {
            o->unk0 |= 1;
        }
    } else {
        o->unk0 &= ~2;
    }
    if (r & 0x4000) {
        o->unk10 = 0;
    }
    if (r & 0x3000) {
        o->unkC = 0;
    }
    return 0;
}

void ObjectFacePlayer(Obj *o) {
    if (o->unk4 >= gPlayer.unk4) {
        o->unk0 |= 1;
    } else {
        o->unk0 &= ~1;
    }
}

short ObjectRandom(void) {
    return RandomNext();
}

short ObjectNoise(Obj *o, int a1) {
    return MathNestedSine((short)(((o - gObjects) * 16 + a1) * 16), kObjectNoiseParams);
}

void ObjectSplashAtWater(Obj *o, int a1, int a2) {
    if (!(gStageFlags & 0x100)) {
        if ((((short)(o->unk8 >> 8) - gWaterLevel) ^ ((short)(a1 >> 8) - gPrevWaterLevel)) & 0x8000) {
            if (ObjectSpawn(o->unk4, o->unk8, (short)(a2 + 2), 0, 3)) {
                SoundPlaySe((short)(a2 + 0x16));
            }
        }
    }
}

void ObjectSplashByDef(Obj *o, int a1) {
    short v = o->unk28->unk3A;

    if (v && !(gStageFlags & 0x100)) {
        if ((((short)(o->unk8 >> 8) - gWaterLevel) ^ ((short)(a1 >> 8) - gPrevWaterLevel)) & 0x8000) {
            if (ObjectSpawn(o->unk4, o->unk8, (short)(v + 2), 0, 3)) {
                SoundPlaySe((short)(v + 0x16));
            }
        }
    }
}
