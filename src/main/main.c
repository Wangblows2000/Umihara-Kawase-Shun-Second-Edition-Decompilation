#include "common.h"

/* Globals defined by this TU (gp-relative here, absolute elsewhere) */
short gDisplayBufferIndex;           /* current display buffer index */
short gFlipEnabled;           /* display enable flag */
unsigned int gPadRaw;    /* pad state */
short gDrawBufferIndex;           /* current OT index */
short gGameRunning;
short gFrameCpuTime;
short gFrameTotalTime;
u16 gPlayerInputHeld;
short gDoorAngle;
/* gStageFlags/gPadHeld are %gp_rel here but absolute from PlayerUpdateDoor on
 * (code_800141B0.c is a separate source file). */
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

/* PsyQ libgpu primitives */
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

/* Player object (instance: gPlayer) */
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

/* VSync callback: flip display/draw buffers, kick OT, sample pad */
void VSyncHandler(void)
{
    if (gFlipEnabled) {
        PutDispEnv(&gDispEnvs[gDisplayBufferIndex]);
        gDisplayBufferIndex = !gDisplayBufferIndex;
        PutDrawEnv(&gDrawEnvs[gDisplayBufferIndex]);
        DrawOTag(&gOrderingTables[gDrawBufferIndex]);
    }
    gPadRaw = PadRead(0);
    if (gPadRaw & 0x10) {
        gPadRaw |= 0x40;
    }
    if (gPadRaw & 0x20) {
        gPadRaw |= 0x80;
    }
    gPadRaw &= ~0x30;
    SoundTick();
}

/* main loop. The attract loop is an inner for(;;) left with break: its
 * NOTE_INSN_LOOP_END stops cse-follow-jumps into the switch block, so the
 * switch keeps ret (s0) and the first test reads v0. `(short)ret == 0` is
 * folded to a zero-extend compare (andi); `(ret << 16) == 0` gives sll 16.
 * Found: `unsigned short ret` fixes the ret = v0 copy order in cases 1/2
 * (an int ret is copied before a0 = 0); `ot = gOrderingTables` just before the
 * loop with the first OT calls on gOrderingTables gives the s0 base + s3 copy. */
void main(void) {
    RECT r;
    short i;
    unsigned short ret;
    OTBUF *ot;

    _96_remove();
    _96_init();
    PadInit(0);
    ResetGraph(0);
    SetGraphDebug(0);
    HeapInit();
    FileSystemInit();
    CardInit();
    ReplayInit();
    SetDefDispEnv(&gDispEnvs[0], 0, 0, 0x140, 0xF0);
    SetDefDispEnv(&gDispEnvs[1], 0, 0xF0, 0x140, 0xF0);
    SetDefDrawEnv(&gDrawEnvs[0], 0, 8, 0x140, 0xE0);
    SetDefDrawEnv(&gDrawEnvs[1], 0, 0xF8, 0x140, 0xE0);
    gDisplayBufferIndex = 0;
    gDrawBufferIndex = 0;
    ClearOTag(&gOrderingTables[0], 0x50);
    ClearOTag(&gOrderingTables[1], 0x50);
    gMusicReverbDelay = 0;
    gFlipEnabled = 0;
    VSyncCallback(VSyncHandler);
    LogoMoviePlay();
    i = 0;
    r.x = 0;
    r.y = 0;
    r.w = 0x400;
    r.h = 0x200;
    ClearImage(&r, 0, 0, 0);
    VSync(0);
    FontLoad();
    RankingInitDefaults();
    CardLoadSystem();
    SoundInit();
    MusicPlay(-1);
    SoundStopAllSe();
    ot = gOrderingTables;
    for (;;) {
        for (;;) {
            SetDispMask(0);
            ScreenClear();
            ret = TitleRun(0);
            if ((short)ret >= 0) {
                break;
            }
            SetDispMask(0);
            ret = StageLoop(i);
            if (++i >= 4) {
                i = 0;
            }
            if ((ret << 16) == 0) {
                RankingShow();
            }
        }
        SetDispMask(0);
        switch ((short)ret) {
        case 0:
            StageLoop(-1);
            break;
        case 1:
            do {
                ScreenClear();
                ClearOTag(&ot[0], 0x50);
                ClearOTag(&ot[1], 0x50);
                ReplayMenuInitScreen((RandomNext() & 0xFF) * 5 / 256);
                ret = MenuRunMode(0, ReplayMenuDrawBackground);
                SetDispMask(0);
                gFlipEnabled = 1;
                VSync(0);
                gFlipEnabled = 0;
                if ((short)ret != 1) {
                    break;
                }
                StageLoop(0x2000);
            } while (1);
            break;
        case 2:
            ret = 0;
            for (;;) {
                ScreenClear();
                ret = PracticeSelectRun((short)ret);
                SetDispMask(0);
                if ((short)ret < 0) {
                    break;
                }
                StageLoop((short)(ret + 0x1000));
                ret = 1;
            }
            break;
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/main/main", sStaffRollFileName);

INCLUDE_RODATA("asm/nonmatchings/main/main", sGameOverFileName);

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
