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
