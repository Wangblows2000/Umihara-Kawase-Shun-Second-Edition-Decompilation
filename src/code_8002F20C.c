#include "common.h"

typedef struct Obj {
    /* 0x00 */ short flags;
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
} Obj; /* size 0x34 */

extern short gWaterLevel;
extern short gBossDefeated;
extern short gDoorTiles[];
extern Obj gObjects[];
extern int kBarrelHookTargetOffsetY[];
extern Obj gPlayer[];
extern u16 gConveyorPaletteA[8][8];
extern u16 gConveyorPaletteB[8][8];

short gMapPixelHeight;
u8 *gMapShapes;
u8 *gMapAttrs;
u16 gMapWidth;
short gConveyorPalettePhase;

void ObjectUpdateStunned(Obj *o);
void ObjectDefMarkNeeded(short a);
Obj *ObjectSpawn(int x, int y, short type, int dir, int e);
void LeggedBarrelRunScript(Obj *o);
short ObjectMoveAndLand(Obj *o);
void ObjectKill(Obj *o);
void ObjectVanish(Obj *o);
void ObjectMoveHookedNoPull(Obj *o, int a);
short MathAtan2(int dx, int dy);
void SoundPlaySe(short id);
short PufferfishUpdateStates(Obj *o);
void StoreImage(RECT *r, void *p);
int LoadImage(RECT *r, void *p);
void DrawSync(int a);

void FrogUpdateStunned(Obj *o) {
    int d;

    if ((o->y >> 8) >= gWaterLevel) {
        d = o->y - (gWaterLevel << 8) - 0x1800;
        if (d >= 0x800) {
            d = 0x800;
        }
        if (d < -0x1000) {
            d = -0x1000;
        }
        o->vy -= d >> 6;
        if (o->vy < -0x200) {
            o->vy = -0x200;
        }
        if (o->vy > 0x200) {
            o->vy = 0x200;
        }
        o->vy -= 0x48;
    }
    ObjectUpdateStunned(o);
}

int ExitLadderInit(Obj *o) {
    short i;
    short row;
    short idx;

    idx = gMapWidth * ((o->y >> 11) + 1) + (o->x >> 11) - 1;
    row = (o->y >> 11) + 1;
    for (i = 0; ; i++, idx += gMapWidth) {
        if (!(gMapShapes[idx] | gMapShapes[idx + 1])) {
            if (gMapAttrs[idx] != 3 || gMapAttrs[idx + 1] != 0) {
                break;
            }
        }
        if (row + i >= gMapPixelHeight) {
            break;
        }
    }
    o->unk30 = (i + 1) << 3;
    o->unk2C = 0;
    return 0;
}

int LeggedBarrelInit(Obj *o) {
    Obj *n;

    o->unk2C = -2;
    o->unk2E = 1;
    ObjectDefMarkNeeded(o->unk22 + 1);
    ObjectDefMarkNeeded(9);
    o->flags |= 0x8000;
    n = ObjectSpawn(o->x, o->y, o->unk22 + 1, o->flags & 3, 3);
    if (n) {
        n->unk2C = o - gObjects;
    }
    o->flags &= 0x7FFF;
    o->y -= 0x600;
    return 0;
}

void LeggedBarrelUpdate(Obj *o) {
    LeggedBarrelRunScript(o);
    if (ObjectMoveAndLand(o)) {
        ObjectKill(o);
    }
}

int BarrelHookTargetInit(void) {
    return 0;
}

void BarrelHookTargetUpdateHooked(Obj *o, int a) {
    Obj *p = &gObjects[o->unk2C];

    if (!(p->flags & 0x8000)) {
        ObjectVanish(o);
    } else {
        o->vx = p->x - o->x;
        o->vy = p->y + kBarrelHookTargetOffsetY[p->unk1C >> 8] - o->y;
    }
    ObjectMoveHookedNoPull(o, a);
}

void BarrelHookTargetUpdate(Obj *o) {
    Obj *p = &gObjects[o->unk2C];

    if (!(p->flags & 0x8000)) {
        ObjectVanish(o);
    } else {
        o->vx = p->x - o->x;
        o->vy = p->y + kBarrelHookTargetOffsetY[p->unk1C >> 8] - o->y;
    }
    ObjectMoveAndLand(o);
}

int SquidSwarmInit(Obj *o) {
    ObjectDefMarkNeeded(o->unk22 + 1);
    o->unk2C = -0x1000;
    o->unk2E = 0x78;
    o->unk30 = -1;
    return 0;
}

int SquidInit(Obj *o, short arg) {
    if (arg == 1) {
        o->unk2E = MathAtan2((gPlayer->x - o->x) >> 8, (gPlayer->y - o->y) >> 8);
    }
    return 0;
}

void SquidUpdateStunned(Obj *o) {
    if (o->unk24 >= 0x1F) {
        o->unk24 = 0x1E;
    }
    if (o->unk24) {
        ObjectUpdateStunned(o);
    } else {
        o->unk1C = 0;
        o->unk30 = 0;
        o->unk2C = (o->unk2C & 0xFFF) | 0x2000;
    }
}

int DoorBoardsInit(Obj *o) {
    o->y -= 0x800;
    return 0;
}

void DoorBoardsUpdate(Obj *o) {
    short idx;

    if (gBossDefeated) {
        idx = (o->y >> 11) * (short)gMapWidth + (o->x >> 11) - 1;
        gMapAttrs[idx] = 2;
        gMapAttrs[idx + 1] = 0;
        gDoorTiles[0] = idx;
        SoundPlaySe(0x1C);
        ObjectKill(o);
    }
}

int PufferfishInit(Obj *o) {
    o->unk2C = 0x100;
    o->unk30 = 0x1000;
    o->unk2E = 0;
    return 0;
}

void PufferfishUpdate(Obj *o) {
    if (PufferfishUpdateStates(o)) {
        ObjectKill(o);
    }
}

/* `x -= dx; col = x;` keeps the int arithmetic (and dx's sign extension)
 * in the arms; a plain `col = x - dx` is narrowed to short by fold. Short col
 * is then reused as the loop counter. The local `w` and the goto give the
 * returns. */
int ObjectNoGroundAhead(Obj *o, short dx) {
    int x;
    short col;
    u16 w;
    short idx;

    x = o->x >> 11;
    if (o->flags & 1) {
        x -= dx;
        col = x;
    } else {
        x += dx;
        col = x;
    }
    w = gMapWidth;
    if ((u16)col < w) {
        idx = col + ((o->y >> 11) + 8) * (short)w;
        for (col = 0; col < 8; col++) {
            if (gMapShapes[idx]) {
                break;
            }
            idx -= w;
        }
        if (col < 8) {
            goto found;
        }
    }
    return 1;
found:
    return 0;
}

void ObjectApproachVelX(Obj *o, short lim, short d) {
    if (o->vx >= lim) {
        o->vx -= d;
        if (o->vx < lim) {
            o->vx = lim;
        }
    } else {
        o->vx += d;
        if (o->vx >= lim) {
            o->vx = lim;
        }
    }
}

/* only diff: load-delay nop lands before label (gas) vs after label (ASPSX) */
void LeggedBarrelAnimateWalk(Obj *o) {
    if (o->vx > 0) {
        o->flags &= ~1;
    }
    if (o->vx < 0) {
        o->flags |= 1;
    }
    o->unk1C += 0x30;
    if (o->unk1C < 0x900) {
        o->unk1C = (o->unk1C & 0xFF) | 0xE00;
    }
    if (o->unk1C >= 0xF00) {
        o->unk1C = (o->unk1C & 0xFF) | 0x900;
    }
}

void BarrelHookTargetFollow(Obj *o) {
    Obj *p = &gObjects[o->unk2C];

    if (!(p->flags & 0x8000)) {
        ObjectVanish(o);
    } else {
        o->vx = p->x - o->x;
        o->vy = p->y + kBarrelHookTargetOffsetY[p->unk1C >> 8] - o->y;
    }
}

void SquidTurnToTarget(Obj *o, short step) {
    short d;

    if (o->unk32 != o->unk2E) {
        d = (o->unk32 - o->unk2E) & 0x200;
        if (d) {
            o->unk2E -= step;
        } else {
            o->unk2E += step;
        }
        if ((d ^ (o->unk32 - o->unk2E)) & 0x200) {
            o->unk2E = o->unk32;
        }
    }
}

void PufferfishAnimate(Obj *o, short a) {
    o->unk1C += a;
    if (o->unk1C >= 0x600) {
        o->unk1C &= 0xFF;
    }
}

void PufferfishTurnUpright(Obj *o, short a) {
    if (o->unk2E) {
        if (o->unk2E & 0x200) {
            o->unk2E += a;
            if (!(o->unk2E & 0x200)) {
                o->unk2E = 0;
            }
        } else {
            o->unk2E -= a;
            if (o->unk2E & 0x200) {
                o->unk2E = 0;
            }
        }
    }
}

void PufferfishRestoreScale(Obj *o, short a) {
    if (o->unk30) {
        if (o->unk30 >= 0x1000) {
            o->unk30 -= a;
            if (o->unk30 < 0x1000) {
                o->unk30 = 0x1000;
            }
        } else {
            o->unk30 += a;
            if (o->unk30 >= 0x1000) {
                o->unk30 = 0x1000;
            }
        }
    }
}

void ConveyorPaletteInit(void) {
    RECT r;
    short i, j;

    r.x = 0xC8;
    r.y = 0x1E3;
    r.w = 8;
    r.h = 1;
    StoreImage(&r, gConveyorPaletteA);
    r.x = 0xE8;
    r.y = 0x1E3;
    r.w = 8;
    r.h = 1;
    StoreImage(&r, gConveyorPaletteB);
    DrawSync(0);
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++) {
            gConveyorPaletteA[i][j] = gConveyorPaletteA[0][(i + j) & 7];
            gConveyorPaletteB[i][j] = gConveyorPaletteB[0][(i + j) & 7];
        }
    }
    gConveyorPalettePhase = 0;
}

void ConveyorPaletteUpdate(void) {
    RECT r;

    r.x = 0xC8;
    r.y = 0x1E3;
    r.w = 8;
    r.h = 1;
    gConveyorPalettePhase = (gConveyorPalettePhase + 0xA0) & 0x7FF;
    LoadImage(&r, gConveyorPaletteA[7 - (gConveyorPalettePhase >> 8)]);
    r.x = 0xD8;
    r.y = 0x1E3;
    r.w = 8;
    r.h = 1;
    LoadImage(&r, gConveyorPaletteA[gConveyorPalettePhase >> 8]);
    r.x = 0xE8;
    r.y = 0x1E3;
    r.w = 8;
    r.h = 1;
    LoadImage(&r, gConveyorPaletteB[7 - (gConveyorPalettePhase >> 8)]);
    r.x = 0xF8;
    r.y = 0x1E3;
    r.w = 8;
    r.h = 1;
    LoadImage(&r, gConveyorPaletteB[gConveyorPalettePhase >> 8]);
}
