#include "common.h"
short gDisplayBufferIndex;           /* current display buffer index */
short gFlipEnabled;           /* display enable flag */
unsigned int gPadRaw;    /* pad state */
short gDrawBufferIndex;           /* current OT index */
short gGameRunning;
short gFrameCpuTime;
short gFrameTotalTime;
u16 gPlayerInputHeld;
short gDoorAngle;
short gStageFlags;
int gPadHeld;
int gPadPressed;
extern s16 kGameOverImagePos[][2];
extern char sGameOverFileName[];
int *gPlayerGfxFile;
char *gPlayerBodyCels;
char *gPlayerArmCels;
char *gPlayerHookImage;
short gPlayerClutX;
short gPlayerClutY;
short gHookClutX;
short gHookClutY;
void *FileLoad(char *name, void *dest);
RECT *ClutAlloc(short);
int LoadImage(RECT *, void *);
extern s16 kDoorAnglePhases[];
extern s16 kDoorPlayerDepth[];
short MapIsBoxBlocked16x32(short, short);

void DebugFrameStub(short a);
extern short gMusicReverbDelay;
void ReplayMenuDrawBackground();
void VSyncHandler(void);
void GameOverRun(void);
typedef struct {
    unsigned addr : 24;
    unsigned len : 8;
    u8 r0, g0, b0, code;
} P_TAG;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad2;
} POLY_FT4; /* 0x28 */

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 w, h;
} SPRT; /* 0x14 */

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 x1, y1;
} LINE_F2; /* 0x10 */

typedef struct {
    u32 tag;
    u32 code[2];
} DR_MODE; /* 0xC */
typedef struct {
    s16 unk0;
    s16 unk2;
    int unk4;
    int unk8;
    int unkC;
    int unk10;
    s16 unk14;
    s16 unk16;
    s16 unk18;
    u16 pad1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    u16 pad22;
    s16 unk24;
    s16 unk26;
    s16 unk28;
    s16 unk2A;
    s16 unk2C;
    s16 unk2E;
    s16 unk30;
    u16 pad32;
    int unk34;
    s16 unk38;
    s16 unk3A;
    int unk3C;
    int unk40;
    int unk44;
    int unk48;
    s16 unk4C;
    s16 unk4E;
    s16 unk50;
    s16 unk52;
    u16 pad54;
    s16 unk56;
    u8 pad58[0x4];
    s16 unk5C;
    s16 unk5E;
    s16 unk60;
    s16 unk62;
    s16 unk64;
    u16 pad66;
    s16 unk68;
    s16 unk6A;
    u16 unk6C;
    u8 pad6E[0x13A];
    int unk1A8;
    s16 unk1AC;
    u16 pad1AE;
    POLY_FT4 ft4a[2];     /* 0x1B0 */
    POLY_FT4 ft4b[2];     /* 0x200 */
    LINE_F2 lines[2][24]; /* 0x250 */
    DR_MODE dm[2];        /* 0x550 */
    SPRT spa[2];          /* 0x568 */
    SPRT spb[2];          /* 0x590 */
} Player;

extern Player gPlayer;
void PlayerInit(Player *o);

void SetPolyFT4(void *); /* SetPolyFT4 */
void SetSprt(void *); /* SetSprt */
void SetShadeTex(void *, int); /* SetSemiTrans */
void SetSemiTrans(void *, int); /* SetShadeTex */
u16 GetClut(int, int); /* GetClut */
u16 GetTPage(int, int, int, int); /* GetTPage */
void SetDrawMode(DR_MODE *, int, int, int, RECT *); /* SetDrawMode */

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 w, h;
} TILE; /* 0x10 */

typedef struct {
    s16 unk0;
    u8 unk2;
    u8 unk3;
    u8 pad4[2];
    u8 unk6;
    u8 unk7;
    s8 unk8[0xC];
    u8 unk14;
    u8 unk15;
    u8 unk16;
    u8 unk17;
    u8 pad18[8];
    s16 unk20[3];
    s16 unk26;
} StageDef; /* 0x28 */

extern StageDef gStageDefs[];
short gStageIndex;
short gStageRunFlags;
short gStageMusic;
short gPlayTimeFrames;
short gPlayTimeSeconds[2];
short gPlayTimeMinutes;
short gStageFrameCount;
short gTimeLeftMinutes;
short gTimerBlinkCount;
short gTimeLeftFrames;
short gTimeLeftSeconds;
short gStageEndTimer;
char *gStaffRollImage;
char gMapFileName[8];
RECT gStaffRollRect;
int gLivePadHeld;
int gLivePadPressed;
short gMapPixelWidth;
short gMapPixelHeight;
extern short gCameraX;
extern short gCameraY;
extern u16 kTextTimeUp[];
extern u16 kTextPause[];
extern char sStaffRollFileName[];
void *FileLoadUnpacked(char *, void *);
RECT *VramAlloc(short, short, short);
short MathLength2D(short, short);
void HudSetMessage(u16 *, short, short);
void ReplayEndRecording(u16);
u16 ReplayReadPad(void);
void StageDrawFrozenFrame(void);

#define setRGB0(p, _r0, _g0, _b0) (p)->r0 = _r0, (p)->g0 = _g0, (p)->b0 = _b0
#define setXY0(p, _x0, _y0) (p)->x0 = _x0, (p)->y0 = _y0
#define setWH(p, _w, _h) (p)->w = _w, (p)->h = _h
#define setUV0(p, _u0, _v0) (p)->u0 = _u0, (p)->v0 = _v0


/* case 1 sets unk6C before unk0 (statement order found with decomp-permuter). */
void PlayerKnockOut(Player *o, short a1, short a2) {
    switch (a1 & 0xFF) {
    case 0:
        if ((o->unk0 & 0x8000) && o->unk60 == 0 && o->unk5C == 0 && o->unk50 == 0) {
            if (a1 & 0x8000) {
                o->unkC = a2;
            } else {
                o->unkC = -a2;
            }
            o->unk10 = -0x400;
            o->unk60 = 0x3C;
            o->unk6C |= 0x80;
            if (o->unk62 == 0) {
                o->unk62 = 0x78;
                o->unk64 = 0;
                SoundPlaySe(0xC);
            }
        } else {
            o->unk60 = 2;
        }
        break;
    case 1:
        if ((o->unk0 & 0x8000) && o->unk60 == 0 && o->unk5C == 0 && o->unk50 == 0) {
            if (a1 & 0x8000) {
                o->unkC = a2;
            } else {
                o->unkC = -a2;
            }
            o->unk10 = -0x400;
            o->unk60 = 0x3C;
            o->unk6C |= 0x80;
            o->unk0 = (o->unk0 & 0xFFFE) | ((a1 & 0x8000) == 0);
            if (o->unk62 == 0) {
                o->unk62 = 0x78;
                o->unk64 = 1;
                SoundPlaySe(0xC);
            }
        } else {
            o->unk60 = 2;
        }
        break;
    }
}

void PlayerInit(Player *o) {
    short i;
    short j;

    o->unk0 = -0x8000;
    o->unk4 = 0x8000;
    o->unk14 = 7;
    o->unk16 = 0xB;
    o->unk1C = -1;
    o->unk1E = -1;
    o->unk26 = -1;
    o->unk24 = -1;
    o->unk8 = 0;
    o->unk2 = 0;
    o->unk10 = 0;
    o->unkC = 0;
    o->unk48 = 0;
    o->unk44 = 0;
    o->unk18 = 0;
    o->unk20 = 0;
    o->unk28 = 0;
    o->unk2A = 0;
    o->unk4E = 0;
    o->unk4C = 0;
    o->unk2E = 0;
    o->unk2C = 0;
    o->unk30 = 0;
    o->unk3C = 0;
    o->unk40 = 0;
    o->unk34 = 0x1E0;
    o->unk5C = 0;
    o->unk50 = 0;
    o->unk52 = 0;
    o->unk56 = 0;
    o->unk60 = 0;
    o->unk62 = 0;
    o->unk64 = 0;
    o->unk68 = 0;
    o->unk6A = 0;
    for (i = 0; i < 2; i++) {
        SetPolyFT4(&o->ft4b[i]);
        SetPolyFT4(&o->ft4a[i]);
        SetShadeTex(&o->ft4b[i], 1);
        SetShadeTex(&o->ft4a[i], 1);
        SetSemiTrans(&o->ft4b[i], 0);
        SetSemiTrans(&o->ft4a[i], 0);
        o->ft4a[i].clut = o->ft4b[i].clut = GetClut(gPlayerClutX, gPlayerClutY);
        o->ft4a[i].tpage = o->ft4b[i].tpage = GetTPage(1, 0, 0x180, 0x100);
        SetDrawMode(&o->dm[i], 0, 0, GetTPage(0, 0, 0x180, 0x100), 0);
        SetSprt(&o->spa[i]);
        SetSprt(&o->spb[i]);
        SetShadeTex(&o->spa[i], 1);
        SetShadeTex(&o->spb[i], 1);
        SetSemiTrans(&o->spa[i], 0);
        SetSemiTrans(&o->spb[i], 0);
        o->spa[i].clut = o->spb[i].clut = GetClut(gHookClutX, gHookClutY);
        for (j = 0; j < 24; j++) {
            ((P_TAG *)&o->lines[i][j])->len = 3;
            ((P_TAG *)&o->lines[i][j])->code = 0x40;
        }
    }
}

int PlayerLeaveLadder(Player *o, int a1) {
    int s10;
    int s4;
    int s8;
    int r;

    if (MapIsBoxBlocked16x32((short)(o->unk4 >> 8), (short)(o->unk8 >> 8))) {
        return 0;
    }
    s10 = o->unk10;
    s4 = o->unk4;
    s8 = o->unk8;
    o->unk10 = 0x100;
    r = CollideMove16x32(o);
    o->unk4 = s4;
    o->unk8 = s8;
    o->unk10 = s10;
    if (r & 1) {
        return 0;
    }
    if (!(r & 0x8000)) {
        if (gPlayerInputHeld & 1) {
            o->unk8 = a1;
            return 0;
        }
        o->unk0 &= ~0x2002;
        if (o->unk62) {
            o->unk2A = 6;
            o->unk2C = 0;
            o->unk28 = 8;
            o->unk4E = 0;
            return -1;
        }
    } else {
        o->unk0 = (o->unk0 & ~0x2000) | 2;
    }
    o->unk2E = 0;
    o->unk10 = 0;
    o->unkC = 0;
    if (gPlayerInputHeld & 8) {
        o->unkC = -0x100;
        o->unk0 |= 1;
    }
    if (gPlayerInputHeld & 2) {
        o->unkC = 0x100;
        o->unk0 &= ~1;
    }
    o->unk2A = 6;
    o->unk2C = 0;
    o->unk28 = 8;
    o->unk4E = 0;
    return -1;
}
