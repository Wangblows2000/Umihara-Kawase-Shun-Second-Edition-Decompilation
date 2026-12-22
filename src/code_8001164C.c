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

INCLUDE_RODATA("asm/nonmatchings/code_8001164C", sStaffRollFileName);

INCLUDE_RODATA("asm/nonmatchings/code_8001164C", sGameOverFileName);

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

/* Stage loop. mode < 0 starts at stage 0, 0x1000 | n starts at stage n; the other
 * modes (0, 0x2000, 0x3000) set up through ReplayLoadStage. Returns -1 on an early exit.
 * The repeated tails (the exit code in each menu case, the tile/dm calls in each
 * draw branch) are separate copies in the source: cross-jumping merges them only
 * after loop.c has counted them, which decides the invariants it hoists.
 * i is a loop counter and also holds table fields (unk26, unk3, unk0, the next stage from
 * unk8), the upload row and the fade level. The target keeps all of them in $s3, so the
 * sharing of one variable is inferred from that. */
int StageLoop(short mode) {
    u8 buf[0x8000];
    short i;
    short x;
    short y;
    short cx;
    short cy;
    short n;
    short tx;
    short k;
    short v;
    char *file;
    int pad;
    short d;
    short s368;
    short s330;
    short h;

    gStageFlags = 0;
    gStaffRollImage = 0;
    if (mode < 0) {
        gStageIndex = 0;
        gStageRunFlags = 0;
        ReplayAddSeparator();
    } else {
        switch (mode & 0xF000) {
        case 0x1000:
            gStageFlags |= 0x800;
            gStageIndex = mode & 0xFF;
            gStageRunFlags = 0;
            ReplayAddSeparator();
            break;
        case 0:
            gStageFlags |= 0x2000;
            ReplayLoadStage(mode);
            break;
        case 0x2000:
            gStageFlags |= 0x1000;
            ReplayLoadStage(mode);
            break;
        case 0x3000:
            gStageFlags |= 0x100;
            ReplayLoadStage(mode);
            break;
        }
    }
    if (!(gStageFlags & 0x100)) {
        gPlayer.unk1AC = 8;
        gPlayer.unk1A8 = 0;
        gStageMusic = -1;
        gPlayTimeFrames = 0;
        gPlayTimeSeconds[0] = 0;
        gPlayTimeMinutes = 0;
    }
    SetDefDispEnv(&gDispEnvs[0], 0, 0, 0x140, 0xF0);
    SetDefDispEnv(&gDispEnvs[1], 0, 0xF0, 0x140, 0xF0);
    SetDefDrawEnv(&gDrawEnvs[0], 0, 8, 0x140, 0xE0);
    SetDefDrawEnv(&gDrawEnvs[1], 0, 0xF8, 0x140, 0xE0);
    gDisplayBufferIndex = 0;
    PutDispEnv(&gDispEnvs[0]);
    PutDrawEnv(&gDrawEnvs[0]);
    gDrawBufferIndex = 0;
    ClearOTag(&gOrderingTables[0], 0x50);
    ClearOTag(&gOrderingTables[1], 0x50);
    StageInitStub();
    MapDrawInit();
    for (;;) {
        if (!(gStageFlags & 0x3900)) {
            i = gStageDefs[gStageIndex].unk26;
            if (i != 0 && (!(i & 0x8000) || !(gStageRunFlags & 2))) {
                s368 = gStageIndex;
                s330 = gStageRunFlags;
                StageLoop((i & 0xFF) | 0x3000);
                SetDispMask(0);
                gStageIndex = s368;
                gStageFlags = 0;
                gStageRunFlags = s330;
            }
        }
        if (gStageMusic != gStageDefs[gStageIndex].unk3) {
            MusicFadeOut();
        }
        BackgroundLoadTextures(gStageDefs[gStageIndex].unk2);
        gStageFrameCount = 0;
        gStageFlags = (gStageFlags & 0x3900) | 0x8000;
        RandomInitFromStage();
        gTimeLeftMinutes = gStageDefs[gStageIndex].unk6;
        gTimeLeftSeconds = gStageDefs[gStageIndex].unk7;
        gTimerBlinkCount = 0;
        gTimeLeftFrames = 0;
        gGameRunning = 1;
        BackgroundLoad(gStageDefs[gStageIndex].unk2);
        gMapFileName[3] = gStageIndex;
        file = FileLoadUnpacked(gMapFileName, 0);
        MapLoadCollision(buf, file);
        MapLoadLayers(file);
        DataUnpackFree(file);
        VramAllocInit();
        SpriteDefsReset();
        PlayerLoad();
        RopeInitMain();
        ObjectSystemInit();
        GimmickInit();
        ConveyorPaletteInit();
        MapScanAttributes();
        ObjectLoadGraphics();
        GimmickLoadSprites();
        if (!(gStageFlags & 0x3900)) {
            for (i = 0; i < 2; i++) {
                if (gStageDefs[gStageIndex].unk8[i] == -2) {
                    break;
                }
            }
            if (i < 2) {
                RECT r;
                u32 line[24];

                if (gStaffRollImage) {
                    DataUnpackFree(gStaffRollImage);
                }
                gStaffRollImage = FileLoadUnpacked(sStaffRollFileName, 0);
                gStaffRollRect = *ClutAlloc(0x10);
                LoadImage(&gStaffRollRect, gStaffRollImage + 0x14);
                gPlayTimeSeconds[1] = GetClut(gStaffRollRect.x, gStaffRollRect.y);
                gStaffRollRect = *VramAlloc(0xC0, 0xF0, 0);
                r = gStaffRollRect;
                r.h = 1;
                for (i = 0; i < 24; i++) {
                    line[i] = -1;
                }
                for (i = 0; i < 240; i++) {
                    r.y = gStaffRollRect.y + i;
                    LoadImage(&r, line);
                }
                DrawSync(0);
            }
        }
        VramAllocFree();
        HudInit();
        DebugStubStageStart();
        ScreenClear();
        gPadHeld = 0;
        gPadPressed = 0;
        GimmickUpdateAll();
        PlayerUpdateMain();
        RopeUpdateMain();
        ObjectUpdateAll();
        ConveyorPaletteUpdate();
        if (gStageFlags & 0x3100) {
            ReplayBegin(mode);
        } else {
            ReplayBegin(-1);
        }
        gStageEndTimer = 0;
        i = gStageDefs[gStageIndex].unk3;
        if (gStageMusic != i) {
            gStageMusic = i;
            MusicPlay(i);
        }
        SetDefDispEnv(&gDispEnvs[0], 0, 0, 0x140, 0xF0);
        SetDefDispEnv(&gDispEnvs[1], 0, 0xF0, 0x140, 0xF0);
        SetDefDrawEnv(&gDrawEnvs[0], 0, 8, 0x140, 0xE0);
        SetDefDrawEnv(&gDrawEnvs[1], 0, 0xF8, 0x140, 0xE0);
        if (gStageFlags & 0x100) {
            gDrawEnvs[1].isbg = 1;
            gDrawEnvs[0].isbg = 1;
            setRGB0(&gDrawEnvs[0], 0, 0, 0);
            setRGB0(&gDrawEnvs[1], 0, 0, 0);
        } else {
            gDrawEnvs[1].isbg = 0;
            gDrawEnvs[0].isbg = 0;
        }
        gDisplayBufferIndex = 0;
        PutDispEnv(&gDispEnvs[0]);
        PutDrawEnv(&gDrawEnvs[0]);
        gDrawBufferIndex = 0;
        ClearOTag(&gOrderingTables[0], 0x50);
        ClearOTag(&gOrderingTables[1], 0x50);
        SetDispMask(1);
        {
            s16 text[8];

            cx = gCameraX;
            cy = gCameraY;
            x = gPlayer.unk38 - 0xA0;
            if (x > gMapPixelWidth - 0x140) {
                x = gMapPixelWidth - 0x140;
            }
            if (x < 0) {
                x = 0;
            }
            y = gPlayer.unk3A - 0x70;
            if (y > gMapPixelHeight - 0xE0) {
                y = gMapPixelHeight - 0xE0;
            }
            if (y < 0) {
                y = 0;
            }
            n = MathLength2D(x - cx, y - cy);
            if (n < 0x300) {
                n = n / 6;
            } else {
                n = 0x80;
            }
            text[0] = 0x8126;
            text[1] = 0x8129;
            text[2] = 0x8125;
            text[3] = 0x812C;
            text[4] = 0x8124;
            text[5] = 0;
            i = gStageDefs[gStageIndex].unk0;
            if (i < 10) {
                text[6] = i + 0x8510;
                tx = 7;
            } else {
                tx = 8;
                text[6] = i / 10 + 0x510;
                text[7] = i % 10 + 0x510;
            }
            gPadHeld = -1;
            gPadPressed = 0;
            if (!(gStageFlags & 0x3100)) {
                for (i = 0; i < 0x80; i++) {
                    gStageFlags |= 1;
                    gFrameCpuTime = VSync(1);
                    DrawSync(0);
                    gFlipEnabled = 1;
                    v = VSync(0);
                    gFlipEnabled = 0;
                    gFrameTotalTime = v;
                    gDrawBufferIndex = (gDrawBufferIndex == 0);
                    ClearOTag(&gOrderingTables[gDrawBufferIndex], 0x50);
                    pad = gPadRaw;
                    gPadPressed = pad & ~gPadHeld;
                    gPadHeld = pad;
                    if (gPadPressed & 0x8F0) {
                        break;
                    }
                    if (i < n) {
                        gCameraX = cx + (x - cx) * i / n;
                        gCameraY = cy + (y - cy) * i / n;
                    } else {
                        gCameraX = x;
                        gCameraY = y;
                    }
                    if (i & 0x10) {
                        HudSetMessage(text, tx, 1);
                    }
                    MapDrawAll();
                    PlayerDrawAll();
                    ObjectDrawAll();
                    GimmickDrawAll();
                    BackgroundDraw();
                    WaterDraw();
                    HudDraw();
                }
            }
            gCameraX = x;
            gCameraY = y;
            PlayerMaskHeldPad();
            gPadHeld = -1;
            gPadPressed = 0;
            gLivePadHeld = -1;
            gLivePadPressed = 0;
            for (;;) {
                DebugFrameStub(gGameRunning);
                if (gGameRunning) {
                    gStageFrameCount++;
                    gStageFlags &= ~1;
                } else {
                    gStageFlags |= 1;
                }
                gFrameCpuTime = VSync(1);
                DrawSync(0);
                gFlipEnabled = 1;
                v = VSync(0);
                gFlipEnabled = 0;
                gFrameTotalTime = v;
                gDrawBufferIndex = (gDrawBufferIndex == 0);
                ClearOTag(&gOrderingTables[gDrawBufferIndex], 0x50);
                pad = gPadRaw;
                gLivePadPressed = pad & ~gLivePadHeld;
                gLivePadHeld = pad;
                if (gLivePadPressed & 0x800) {
                    if (gStageFlags & 0x2000) {
                        if (gStaffRollImage) {
                            DataUnpackFree(gStaffRollImage);
                            gStaffRollImage = 0;
                        }
                        MusicPlay(-1);
                        SoundStopAllSe();
                        DrawSync(0);
                        return -1;
                    }
                    if (!(gStageFlags & 0x2300)) {
                        gGameRunning ^= 1;
                        SoundPlaySe(0x16);
                        MusicSetPauseVolume(gGameRunning & 1);
                    }
                }
                pad = gPadRaw;
                if (gGameRunning && (gStageFlags & 0x3100)) {
                    v = ReplayReadPad();
                    pad = (pad & 0xF00) | (v & 0xF0FF);
                    if (v == -1) {
                        if (gStaffRollImage) {
                            DataUnpackFree(gStaffRollImage);
                            gStaffRollImage = 0;
                        }
                        if (!(gStageFlags & 0x100)) {
                            MusicPlay(-1);
                        }
                        SoundStopAllSe();
                        DrawSync(0);
                        return -1;
                    }
                }
                gPadPressed = pad & ~gPadHeld;
                gPadHeld = pad;
                if (gGameRunning && !(gStageFlags & 0x3100)) {
                    ReplayRecordPad(pad & 0xF0FF);
                }
                if ((gPadRaw & 0x8C0) && (gStageFlags & 0x100)) {
                    if (gStaffRollImage) {
                        DataUnpackFree(gStaffRollImage);
                        gStaffRollImage = 0;
                    }
                    SoundStopAllSe();
                    DrawSync(0);
                    return -1;
                }
                if (gGameRunning) {
                    GimmickUpdateAll();
                    PlayerUpdateMain();
                    RopeUpdateMain();
                    ObjectUpdateAll();
                    ConveyorPaletteUpdate();
                    EnemySpawnUpdate();
                    WaterAdvance();
                    if (!(gStageFlags & 0x3D00)) {
                        if (++gPlayTimeFrames >= 60) {
                            gPlayTimeFrames = 0;
                            if (++gPlayTimeSeconds[0] >= 60) {
                                gPlayTimeSeconds[0] = 0;
                                if (++gPlayTimeMinutes >= 100) {
                                    gPlayTimeMinutes = 99;
                                    gPlayTimeSeconds[0] = 59;
                                    gPlayTimeFrames = 59;
                                }
                            }
                        }
                    }
                    if (--gTimerBlinkCount < 0) {
                        gTimerBlinkCount = 59;
                    }
                    if (!(gStageFlags & 0x400)) {
                        if (--gTimeLeftFrames < 0) {
                            gTimeLeftFrames = 59;
                            if (gTimeLeftMinutes == 0) {
                                if (gTimeLeftSeconds < 11) {
                                    SoundPlaySe(0x11);
                                }
                                if (gTimeLeftSeconds == 20) {
                                    SoundPlaySe(0x12);
                                }
                                if (gTimeLeftSeconds == 30) {
                                    SoundPlaySe(0x12);
                                }
                            }
                            if (--gTimeLeftSeconds < 0) {
                                gTimeLeftSeconds = 59;
                                if (--gTimeLeftMinutes < 0) {
                                    gTimeLeftFrames = 0;
                                    gTimeLeftSeconds = 0;
                                    gTimeLeftMinutes = 0;
                                    HudSetMessage(kTextTimeUp, 7, 0xB4);
                                    PlayerStartDeath(&gPlayer, 4);
                                    gStageFlags |= 0x400;
                                }
                            }
                        }
                    }
                    if (gStageEndTimer) {
                        if (--gStageEndTimer == 0) {
                            break;
                        }
                    }
                } else {
                    if (!(gPadHeld & 0xF)) {
                        HudSetMessage(kTextPause, 5, 1);
                    }
                }
                CameraFollowPlayer();
                MapDrawAll();
                PlayerDrawAll();
                ObjectDrawAll();
                GimmickDrawAll();
                if (!(gStageFlags & 0x100)) {
                    BackgroundDraw();
                    WaterDraw();
                    HudDraw();
                }
                if (!gGameRunning && (gPadPressed & 0x100)) {
                    switch (gStageFlags & 0x3900) {
                    default:
                        if (MenuRunMode(1, StageDrawFrozenFrame)) {
                            ReplayEndRecording(0);
                            if (gStaffRollImage) {
                                DataUnpackFree(gStaffRollImage);
                                gStaffRollImage = 0;
                            }
                            MusicPlay(-1);
                            SoundStopAllSe();
                            gStageFlags |= 0x80;
                            DrawSync(0);
                            return -1;
                        }
                        break;
                    case 0x800:
                        if (MenuRunMode(1, StageDrawFrozenFrame)) {
                            if (gStaffRollImage) {
                                DataUnpackFree(gStaffRollImage);
                                gStaffRollImage = 0;
                            }
                            MusicPlay(-1);
                            SoundStopAllSe();
                            gStageFlags |= 0x80;
                            DrawSync(0);
                            return -1;
                        }
                        break;
                    case 0x1000:
                        if (MenuRunMode(2, StageDrawFrozenFrame)) {
                            if (gStaffRollImage) {
                                DataUnpackFree(gStaffRollImage);
                                gStaffRollImage = 0;
                            }
                            MusicPlay(-1);
                            SoundStopAllSe();
                            gStageFlags |= 0x80;
                            DrawSync(0);
                            return -1;
                        }
                        break;
                    }
                }
                if (!(gStageFlags & 0x8000) && gStageEndTimer == 0) {
                    gStageEndTimer = 120;
                    if (!(gStageFlags & 0x3100)) {
                        ReplayEndRecording((gStageFlags & 0x4000) ? 2 : 1);
                    }
                    if (!(gStageFlags & 0x3900)) {
                        if (gStageFlags & 0x4000) {
                            if (gStageDefs[gStageIndex].unk8[gPlayer.unk5E] < 0) {
                                gStageEndTimer = 1;
                                gStageFlags |= 0x200;
                            }
                        } else if (gPlayer.unk1AC == 0) {
                            gStageEndTimer = 150;
                            MusicFadeOut(1);
                        }
                    }
                }
            }
            if ((gStageFlags & 0xF980) == 0x4000
                && gStageDefs[gStageIndex].unk8[gPlayer.unk5E] < 0) {
                SPRT s1[2];
                SPRT s2[2];
                RECT r2;
                DR_MODE dm[2];
                TILE tile[2];
                short vx;
                u16 vy;
                short l;
                short j;

                vx = gStaffRollRect.x;
                vy = gStaffRollRect.y;
                for (i = 0; i < 2; i++) {
                    SetSprt(&s1[i]);
                    SetShadeTex(&s1[i], 1);
                    setXY0(&s1[i], 0x40, 0);
                    setWH(&s1[i], 0xC0, 0);
                    setUV0(&s1[i], (vx - (vx & 0xFFC0)) * 4, vy);
                    s1[i].clut = gPlayTimeSeconds[1];
                    s2[i] = s1[i];
                    SetDrawMode(&dm[i], 0, 0, GetTPage(0, 2, vx & 0xFFC0, vy & 0xFF00), 0);
                    SetTile(&tile[i]);
                    setXY0(&tile[i], 0, 0);
                    setWH(&tile[i], 0x140, 0xE0);
                    SetShadeTex(&tile[i], 0);
                    SetSemiTrans(&tile[i], 1);
                    setRGB0(&tile[i], 0, 0, 0);
                }
                vy &= 0xFF;
                j = -0xB6;
                k = 0;
                l = 0;
                r2 = gStaffRollRect;
                r2.h = 1;
                for (;;) {
                    DebugFrameStub(gGameRunning);
                    gStageFrameCount++;
                    gFrameCpuTime = VSync(1);
                    gFlipEnabled = 1;
                    v = VSync(0);
                    gFlipEnabled = 0;
                    gFrameTotalTime = v;
                    gDrawBufferIndex = (gDrawBufferIndex == 0);
                    ClearOTag(&gOrderingTables[gDrawBufferIndex], 0x50);
                    pad = gPadRaw;
                    gPadPressed = pad & ~gPadHeld;
                    gPadHeld = pad;
                    if (gPadPressed & 0x800) {
                        break;
                    }
                    GimmickUpdateAll();
                    ObjectUpdateAll();
                    ConveyorPaletteUpdate();
                    EnemySpawnUpdate();
                    MapDrawAll();
                    PlayerDrawAll();
                    ObjectDrawAll();
                    GimmickDrawAll();
                    BackgroundDraw();
                    WaterDraw();
                    HudDraw();
                    d = k;
                    if (j >= 0) {
                        if (l == 0) {
                            if (++k >= 240) {
                                k = 0;
                            }
                        }
                        if (d != k) {
                            i = k + 0xE0;
                            if (i >= 240) {
                                i = k - 0x10;
                            }
                            r2.y = gStaffRollRect.y + i;
                            if (j < 0x578) {
                                LoadImage(&r2, &gStaffRollImage[j * 0x60 + 0x40]);
                            } else {
                                LoadImage(&r2, gStaffRollImage + 0x40);
                            }
                        }
                        setRGB0(&tile[gDrawBufferIndex], 0x40, 0x40, 0x40);
                        h = 240 - k;
                        if (h < 0xE0) {
                            s1[gDrawBufferIndex].v0 = vy + k;
                            s1[gDrawBufferIndex].h = h;
                            s2[gDrawBufferIndex].y0 = h;
                            s2[gDrawBufferIndex].h = 0xE0 - h;
                            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0x4F], &s1[gDrawBufferIndex]);
                            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0x4F], &s2[gDrawBufferIndex]);
                            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0x4F], &tile[gDrawBufferIndex]);
                            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0x4F], &dm[gDrawBufferIndex]);
                        } else {
                            s1[gDrawBufferIndex].v0 = vy + k;
                            s1[gDrawBufferIndex].h = 0xE0;
                            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0x4F], &s1[gDrawBufferIndex]);
                            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0x4F], &tile[gDrawBufferIndex]);
                            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0x4F], &dm[gDrawBufferIndex]);
                        }
                    } else {
                        i = j * 2 + 0xB8;
                        if (i < 0) {
                            i = 0;
                        }
                        if (i >= 0x40) {
                            i = 0x40;
                        }
                        setRGB0(&tile[gDrawBufferIndex], i, i, i);
                        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0x4F], &tile[gDrawBufferIndex]);
                        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0x4F], &dm[gDrawBufferIndex]);
                    }
                    if (++l >= 2) {
                        l = 0;
                        if (++j >= 0x6D0) {
                            break;
                        }
                        if (j == 0x61C) {
                            MusicFadeOut(0);
                        }
                    }
                }
                gStageRunFlags |= 0x8000;
            }
            SoundStopAllSe();
            SetDispMask(0);
            DrawSync(0);
            CameraSaveRatio();
            if (!(gStageFlags & 0x3100)) {
                ReplayEndRecording((gStageFlags & 0x4000) ? 2 : 1);
                if ((gStageFlags & 0x4080) == 0x4000) {
                    StageDef *p = &gStageDefs[gStageIndex];

                    d = gTimeLeftMinutes - p->unk14;
                    if (d == 0) {
                        d = gTimeLeftSeconds - p->unk15;
                        if (d == 0) {
                            d = gTimeLeftFrames - p->unk16;
                        }
                    }
                    if (d >= 0) {
                        p->unk14 = gTimeLeftMinutes;
                        p->unk15 = gTimeLeftSeconds;
                        p->unk16 = gTimeLeftFrames;
                    }
                }
            }
            if (gStaffRollImage) {
                DataUnpackFree(gStaffRollImage);
                gStaffRollImage = 0;
            }
            if (gStageFlags & 0x3980) {
                break;
            }
            gStageRunFlags |= 2;
            if (gStageFlags & 0x4000) {
                StageDef *p;
                short ev;

                p = &gStageDefs[gStageIndex];
                k = gPlayer.unk5E;
                p->unk17 |= 1 << k;
                i = p->unk8[k];
                if (i < 0) {
                    break;
                }
                ev = gStageDefs[gStageIndex].unk20[k];
                if (ev != 0) {
                    ScreenClear();
                    switch (ev) {
                    case 1:
                        ExitPictureShow(0);
                        break;
                    case 2:
                        ExitPictureShow(1);
                        break;
                    case 3:
                        ExitPictureShow(2);
                        break;
                    case 4:
                        ExitPictureShow(3);
                        break;
                    case 5:
                        ExitPictureShow(4);
                        break;
                    }
                    MusicFadeOut(2);
                    SetDispMask(0);
                    gStageMusic = -1;
                }
                gStageIndex = i;
                gStageRunFlags = 0;
            } else if (--gPlayer.unk1AC == -1) {
                break;
            }
        }
    }
    if (gStaffRollImage) {
        DataUnpackFree(gStaffRollImage);
        gStaffRollImage = 0;
    }
    MusicPlay(-1);
    SoundStopAllSe();
    if (!(gStageFlags & 0x3900)) {
        GameOverRun();
        SetDispMask(0);
        ScreenClear();
        RankingEnter((u8)gPlayTimeMinutes, (u8)gPlayTimeSeconds[0], (u8)gPlayTimeFrames,
                      (gStageRunFlags & 0x8000) ? -1 : gStageDefs[gStageIndex].unk0);
        SetDispMask(0);
        ScreenClear();
    }
    DrawSync(0);
    return 0;
}

void GameOverRun(void) {
    RECT r;
    SPRT spr[2];
    DR_MODE dm[2];
    short i;
    short frame;
    short n;
    short v;
    int k;
    s16 (*tbl)[2];
    int *file;

    SetDispMask(0);
    ScreenClear();
    file = FileLoad(sGameOverFileName, 0);
    for (i = 0; i < 3; i++) {
        r.x = kGameOverImagePos[i][0];
        r.y = kGameOverImagePos[i][1];
        r.w = 0x100;
        r.h = 0xE0;
        LoadImage(&r, (char *)file + file[i] + 0x14);
    }
    FileRelease(file);
    SetDefDispEnv(&gDispEnvs[0], 0, 0, 0x100, 0xF0);
    SetDefDispEnv(&gDispEnvs[1], 0, 0xF0, 0x100, 0xF0);
    SetDefDrawEnv(&gDrawEnvs[0], 0, 8, 0x100, 0xE0);
    SetDefDrawEnv(&gDrawEnvs[1], 0, 0xF8, 0x100, 0xE0);
    gDrawEnvs[1].isbg = 0;
    gDrawEnvs[0].isbg = 0;
    gDrawBufferIndex = 0;
    ClearOTag(&gOrderingTables[0], 0x50);
    ClearOTag(&gOrderingTables[1], 0x50);
    XaPlayTrack(0);
    SetDispMask(1);
    frame = 0;
    n = 0;
    gPadHeld = -1;
    do {
        gFrameCpuTime = VSync(1);
        DrawSync(0);
        gFlipEnabled = 1;
        v = VSync(0);
        gFlipEnabled = 0;
        gFrameTotalTime = v;
        gDrawBufferIndex = (gDrawBufferIndex == 0);
        ClearOTag(&gOrderingTables[gDrawBufferIndex], 0x50);
        n++;
        gPadPressed = gPadRaw & ~gPadHeld;
        gPadHeld = gPadRaw;
        if (n >= 24) {
            n = 0;
        }
        k = n >> 3;
        SetSprt(&spr[gDrawBufferIndex]);
        SetShadeTex(&spr[gDrawBufferIndex], 1);
        (&spr[gDrawBufferIndex])->x0 = 0;
        tbl = kGameOverImagePos;
        (&spr[gDrawBufferIndex])->y0 = 0;
        (&spr[gDrawBufferIndex])->w = 0x100;
        (&spr[gDrawBufferIndex])->h = 0xE0;
        (&spr[gDrawBufferIndex])->u0 = 0;
        (&spr[gDrawBufferIndex])->v0 = 0;
        SetDrawMode(&dm[gDrawBufferIndex], 0, 0, GetTPage(2, 0, tbl[k][0], tbl[k][1]), 0);
        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0x4E], &spr[gDrawBufferIndex]);
        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[0x4E], &dm[gDrawBufferIndex]);
        if (gPadPressed & 0x800) {
            break;
        }
    } while (++frame < 600);
    DrawSync(0);
    SetDispMask(0);
    XaPlayTrack(-1);
}

/* debug printf stub (varargs: arg regs spilled to home area) */
void DebugPrintf(char *fmt, ...) {
}

void DebugStubStageStart(void) {
}

void DebugFrameStub(short a) {
}

void DebugEmptyStub1(void) {
}

void DebugEmptyStub2(void) {
}

void DebugEmptyStub3(void) {
}

void DebugEmptyStub4(void) {
}

void FrameSwap(void) {
    short r;

    DebugFrameStub(gGameRunning);
    gFrameCpuTime = VSync(1);
    DrawSync(0);
    gFlipEnabled = 1;
    r = VSync(0);
    gFlipEnabled = 0;
    gFrameTotalTime = r;
    gDrawBufferIndex = (gDrawBufferIndex == 0);
    ClearOTag(&gOrderingTables[gDrawBufferIndex], 0x50);
}

void FatalError(void) {
    *(short *)-2 = 0;
    for (;;) {
    }
}

short FrameFlipWait(void) {
    short r;

    gFlipEnabled = 1;
    r = VSync(0);
    gFlipEnabled = 0;
    return r;
}

void StageDrawFrozenFrame(void) {
    short r;

    DebugFrameStub(gGameRunning);
    gFrameCpuTime = VSync(1);
    DrawSync(0);
    gFlipEnabled = 1;
    r = VSync(0);
    gFlipEnabled = 0;
    gFrameTotalTime = r;
    gDrawBufferIndex = (gDrawBufferIndex == 0);
    ClearOTag(&gOrderingTables[gDrawBufferIndex], 0x50);
    CameraFollowPlayer();
    MapDrawAll();
    PlayerDrawAll();
    ObjectDrawAll();
    GimmickDrawAll();
    BackgroundDraw();
    WaterDraw();
    HudDraw();
}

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
