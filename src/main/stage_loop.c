/* Stage loop: loads the stages, runs their frames with pause, clock and replay,
   shows the staff roll and goes on to the next stage. Also the game over
   screen, the frame swap functions and the empty debug functions. */
#include "common.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "game/file.h"
#include "game/gimmick.h"
#include "game/hud.h"
#include "game/input.h"
#include "game/main.h"
#include "game/map.h"
#include "game/menu.h"
#include "game/object.h"
#include "game/player.h"
#include "game/ranking.h"
#include "game/replay.h"
#include "game/sound.h"
#include "game/sprite.h"
#include "game/stage.h"
#include "game/util.h"
#ifdef DREAMCAST
#include "platform_dc.h"
#include "vmu_lcd.h"

#define VMU_GAME_OVER_FRAMES 120 /* the display of the VMU keeps the numbers so long */
#endif

#define MUSIC_NOT_LOADED (-1) /* gStageMusic */

/* scroll from the last camera position to the player */
#define INTRO_FRAMES 0x80
#define INTRO_SCROLL_SPEED 6 /* pixels per frame */

/* staff roll: a TIM with 4 bits per pixel; a window of it is kept in VRAM as a ring of lines */
#define STAFF_ROLL_WIDTH 192
#define STAFF_ROLL_WINDOW_LINES 240
#define STAFF_ROLL_IMAGE_LINES 1400
#define STAFF_ROLL_BYTES_PER_LINE (STAFF_ROLL_WIDTH / 2)
#define STAFF_ROLL_START_STEP (-182)  /* steps of two frames; the roll itself starts at 0 */
#define STAFF_ROLL_MUSIC_END_STEP 1564
#define STAFF_ROLL_END_STEP 1744
#define STAFF_ROLL_SHADE 0x40         /* taken from the colors of the stage behind the text */
#define STAFF_ROLL_FADE_START 184     /* the stage gets darker from step -184 / 2 on */
#define TIM4_CLUT_OFFSET 0x14
#define TIM4_PIXEL_OFFSET 0x40

#define GAME_OVER_FRAMES 600
#define GAME_OVER_PICTURES 3
#define GAME_OVER_WIDTH 256 /* screen and pictures */
#define TIM16_PIXEL_OFFSET 0x14

/* Defined here: reached through $gp */
short gDisplayBufferIndex;
short gFlipEnabled;
u_int gPadRaw;
short gDrawBufferIndex;
short gGameRunning;
short gFrameCpuTime;
short gFrameTotalTime;
short gStageFlags;
u_int gPadHeld;
u_int gPadPressed;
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

static inline void StaffRollFree(void) {
    if (gStaffRollImage) {
        DataUnpackFree(gStaffRollImage);
        gStaffRollImage = 0;
    }
}

/* Ends the frame that was drawn last (waits for the GPU and the VSync, whose
   handler swaps the buffers) and clears the ordering table of the next one. */
static inline void FrameStart(void) {
    short time;

    gFrameCpuTime = VSync(1);
    DrawSync(0);
    gFlipEnabled = 1;
    time = VSync(0);
    gFlipEnabled = 0;
    gFrameTotalTime = time;
    gDrawBufferIndex = (gDrawBufferIndex == 0);
    ClearOTag(gOrderingTables[gDrawBufferIndex].ot, OT_LENGTH);
}

/* Draws all layers of the stage. */
static inline void StageDraw(void) {
    MapDrawAll();
    PlayerDrawAll();
    ObjectDrawAll();
    GimmickDrawAll();
    BackgroundDraw();
    WaterDraw();
    HudDraw();
}

/* not in util.h: some callers need another type */
short MathLength2D(short x, short y);

/* Plays stages until the game is over, the ending is reached or the player
   leaves; the modes other than the normal game play only one stage. mode: STAGE_MODE_*.
   A lesson replay calls the function again before the stage. Returns -1 when it was left
   early (menu, START in a demo, end of the replay data), else 0.
   i is also used for the lesson, music, field number, next stage and the lines
   of the staff roll: the original code needs one variable for all of them. */
int StageLoop(short mode) {
    u_char mapBuffer[MAP_BUFFER_SIZE];
    short i;
    short startX;
    short startY;
    short fromX;
    short fromY;
    short scrollFrames; /* first the distance */
    short textLength;
    short topLine; /* line of the staff roll window at the upper edge of the screen */
    short recordedPad;
    char *file;
    int pad;
    short fadeSpeed; /* what the missing argument of MusicFadeOut is in the original */

    gStageFlags = 0;
    gStaffRollImage = 0;
    if (mode < 0) {
        gStageIndex = 0;
        gStageRunFlags = 0;
        ReplayAddSeparator();
    } else {
        switch (mode & STAGE_MODE_MASK) {
        case STAGE_MODE_PRACTICE:
            gStageFlags |= STAGE_FLAG_PRACTICE;
            gStageIndex = mode & STAGE_MODE_NUMBER_MASK;
            gStageRunFlags = 0;
            ReplayAddSeparator();
            break;
        case STAGE_MODE_DEMO:
            gStageFlags |= STAGE_FLAG_DEMO;
            ReplayLoadStage(mode);
            break;
        case STAGE_MODE_REPLAY:
            gStageFlags |= STAGE_FLAG_REPLAY;
            ReplayLoadStage(mode);
            break;
        case STAGE_MODE_LESSON:
            gStageFlags |= STAGE_FLAG_LESSON;
            ReplayLoadStage(mode);
            break;
        }
    }
    if (!(gStageFlags & STAGE_FLAG_LESSON)) {
        gPlayer.lives = START_LIVES;
        gPlayer.score = 0;
        gStageMusic = MUSIC_NOT_LOADED;
        gPlayTimeFrames = 0;
        gPlayTimeSeconds[0] = 0;
        gPlayTimeMinutes = 0;
    }
    ScreenSetup(SCREEN_WIDTH);
    gDisplayBufferIndex = 0;
    PutDispEnv(&gDispEnvs[0]);
    PutDrawEnv(&gDrawEnvs[0]);
    gDrawBufferIndex = 0;
    ClearOTag(gOrderingTables[0].ot, OT_LENGTH);
    ClearOTag(gOrderingTables[1].ot, OT_LENGTH);
    StageInitStub();
    MapDrawInit();
    fadeSpeed = 2;
    for (;;) {
#ifdef DREAMCAST
        /* a lesson leaves the numbers of the stage that follows it */
        if (!(gStageFlags & (STAGE_FLAG_DEMO | STAGE_FLAG_LESSON))) {
            VmuLcdShowField(gStageDefs[gStageIndex].fieldNumber, &gPlayer.lives);
        }
#endif
        if (!(gStageFlags & STAGE_FLAG_MODE_MASK)) {
            i = gStageDefs[gStageIndex].lessonReplay;
            if (i != 0 && (!(i & STAGE_LESSON_FIRST_TRY) || !(gStageRunFlags & STAGE_RUN_RETRY))) {
                short savedStage = gStageIndex;
                short savedRunFlags = gStageRunFlags;

                StageLoop((i & STAGE_MODE_NUMBER_MASK) | STAGE_MODE_LESSON);
                SetDispMask(0);
                fadeSpeed = 1;
                gStageIndex = savedStage;
                gStageFlags = 0;
                gStageRunFlags = savedRunFlags;
            }
        }
        if (gStageMusic != gStageDefs[gStageIndex].music) {
#ifdef DREAMCAST
            MusicFadeOut(fadeSpeed);
#else
            MusicFadeOut(); /* the original passes no speed here */
#endif
        }
        BackgroundLoadTextures(gStageDefs[gStageIndex].area);
        gStageFrameCount = 0;
        gStageFlags = (gStageFlags & STAGE_FLAG_MODE_MASK) | STAGE_FLAG_RUNNING;
        RandomInitFromStage();
        gTimeLeftMinutes = gStageDefs[gStageIndex].timeMinutes;
        gTimeLeftSeconds = gStageDefs[gStageIndex].timeSeconds;
        gTimerBlinkCount = 0;
        gTimeLeftFrames = 0;
        gGameRunning = 1;
        BackgroundLoad(gStageDefs[gStageIndex].area);
        gMapFileName[3] = gStageIndex;
        file = FileLoadUnpacked(gMapFileName, 0);
        MapLoadCollision(mapBuffer, file);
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
        /* load the staff roll when the first or second exit leads to the ending */
        if (!(gStageFlags & STAGE_FLAG_MODE_MASK)) {
            for (i = 0; i < 2; i++) {
                if (gStageDefs[gStageIndex].exits[i] == STAGE_EXIT_ENDING) {
                    break;
                }
            }
            if (i < 2) {
                RECT lineRect;
                u_long line[STAFF_ROLL_BYTES_PER_LINE / 4];

                if (gStaffRollImage) {
                    DataUnpackFree(gStaffRollImage);
                }
                gStaffRollImage = FileLoadUnpacked(sStaffRollFileName, 0);
                gStaffRollRect = *ClutAlloc(0x10);
                LoadImage(&gStaffRollRect, gStaffRollImage + TIM4_CLUT_OFFSET);
                gPlayTimeSeconds[1] = GetClut(gStaffRollRect.x, gStaffRollRect.y); /* CLUT of the staff roll */
                gStaffRollRect = *VramAlloc(STAFF_ROLL_WIDTH, STAFF_ROLL_WINDOW_LINES, 0);
                lineRect = gStaffRollRect;
                lineRect.h = 1;
                /* fill the window with color 15 */
                for (i = 0; i < STAFF_ROLL_BYTES_PER_LINE / 4; i++) {
                    line[i] = -1;
                }
                for (i = 0; i < STAFF_ROLL_WINDOW_LINES; i++) {
                    lineRect.y = gStaffRollRect.y + i;
                    LoadImage(&lineRect, line);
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
        if (gStageFlags & STAGE_FLAG_PLAYBACK_MASK) {
            ReplayBegin(mode);
        } else {
            ReplayBegin(STAGE_MODE_NEW_GAME);
        }
        gStageEndTimer = 0;
        i = gStageDefs[gStageIndex].music;
        if (gStageMusic != i) {
            gStageMusic = i;
            MusicPlay(i);
        }
        ScreenSetup(SCREEN_WIDTH);
        if (gStageFlags & STAGE_FLAG_LESSON) {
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
        ClearOTag(gOrderingTables[0].ot, OT_LENGTH);
        ClearOTag(gOrderingTables[1].ot, OT_LENGTH);
        SetDispMask(1);
        {
            short text[8];

            /* introduction: scroll to the player with "FIELD n" blinking */
            fromX = gCameraX;
            fromY = gCameraY;
            startX = gPlayer.pixelX - SCREEN_WIDTH / 2;
            if (startX > gMapPixelWidth - SCREEN_WIDTH) {
                startX = gMapPixelWidth - SCREEN_WIDTH;
            }
            if (startX < 0) {
                startX = 0;
            }
            startY = gPlayer.pixelY - SCREEN_HEIGHT / 2;
            if (startY > gMapPixelHeight - SCREEN_HEIGHT) {
                startY = gMapPixelHeight - SCREEN_HEIGHT;
            }
            if (startY < 0) {
                startY = 0;
            }
            scrollFrames = MathLength2D(startX - fromX, startY - fromY);
            if (scrollFrames < INTRO_FRAMES * INTRO_SCROLL_SPEED) {
                scrollFrames = scrollFrames / INTRO_SCROLL_SPEED;
            } else {
                scrollFrames = INTRO_FRAMES;
            }
            text[0] = HUD_WIDE_CHAR('F', 1);
            text[1] = HUD_WIDE_CHAR('I', 1);
            text[2] = HUD_WIDE_CHAR('E', 1);
            text[3] = HUD_WIDE_CHAR('L', 1);
            text[4] = HUD_WIDE_CHAR('D', 1);
            text[5] = 0; /* space */
            i = gStageDefs[gStageIndex].fieldNumber;
            if (i < 10) {
                text[6] = HUD_WIDE_CHAR('0', 5) + i;
                textLength = 7;
            } else {
                textLength = 8;
                text[6] = HUD_CHAR('0', 5) + i / 10;
                text[7] = HUD_CHAR('0', 5) + i % 10;
            }
            gPadHeld = -1;
            gPadPressed = 0;
            if (!(gStageFlags & STAGE_FLAG_PLAYBACK_MASK)) {
                for (i = 0; i < INTRO_FRAMES; i++) {
                    gStageFlags |= STAGE_FLAG_FROZEN;
                    FrameStart();
                    pad = gPadRaw;
                    gPadPressed = pad & ~gPadHeld;
                    gPadHeld = pad;
                    if (gPadPressed & (PAD_START | PAD_CONFIRM | PAD_CANCEL | PAD_CIRCLE | PAD_TRIANGLE)) {
                        break;
                    }
                    if (i < scrollFrames) {
                        gCameraX = fromX + (startX - fromX) * i / scrollFrames;
                        gCameraY = fromY + (startY - fromY) * i / scrollFrames;
                    } else {
                        gCameraX = startX;
                        gCameraY = startY;
                    }
                    if (i & 0x10) {
                        HudSetMessage(text, textLength, 1);
                    }
                    StageDraw();
                }
            }
            gCameraX = startX;
            gCameraY = startY;
            PlayerMaskHeldPad();
            gPadHeld = -1;
            gPadPressed = 0;
            gLivePadHeld = -1;
            gLivePadPressed = 0;
            for (;;) {
                DebugFrameStub(gGameRunning);
                if (gGameRunning) {
                    gStageFrameCount++;
                    gStageFlags &= ~STAGE_FLAG_FROZEN;
                } else {
                    gStageFlags |= STAGE_FLAG_FROZEN;
                }
                FrameStart();
                pad = gPadRaw;
                gLivePadPressed = pad & ~gLivePadHeld;
                gLivePadHeld = pad;
                if (gLivePadPressed & PAD_START) {
                    if (gStageFlags & STAGE_FLAG_DEMO) {
                        StaffRollFree();
                        MusicPlay(MUSIC_NONE);
                        SoundStopAllSe();
                        DrawSync(0);
                        return -1;
                    }
                    if (!(gStageFlags & (STAGE_FLAG_DEMO | STAGE_FLAG_ENDING | STAGE_FLAG_LESSON))) {
                        gGameRunning ^= 1;
                        SoundPlaySe(SE_PAUSE);
                        MusicSetPauseVolume(gGameRunning & 1);
                    }
                }
                pad = gPadRaw;
                if (gGameRunning && (gStageFlags & STAGE_FLAG_PLAYBACK_MASK)) {
                    recordedPad = ReplayReadPad();
                    pad = (pad & REPLAY_LIVE_PAD_MASK) | (recordedPad & REPLAY_PAD_MASK);
                    if (recordedPad == -1) {
                        StaffRollFree();
                        if (!(gStageFlags & STAGE_FLAG_LESSON)) {
                            MusicPlay(MUSIC_NONE);
                        }
                        SoundStopAllSe();
                        DrawSync(0);
                        return -1;
                    }
                }
                gPadPressed = pad & ~gPadHeld;
                gPadHeld = pad;
                if (gGameRunning && !(gStageFlags & STAGE_FLAG_PLAYBACK_MASK)) {
                    ReplayRecordPad(pad & REPLAY_PAD_MASK);
                }
                if ((gPadRaw & (PAD_START | PAD_CONFIRM | PAD_CANCEL)) && (gStageFlags & STAGE_FLAG_LESSON)) {
                    StaffRollFree();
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
                    if (!(gStageFlags & (STAGE_FLAG_MODE_MASK | STAGE_FLAG_CLOCK_STOPPED))) {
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
                    if (!(gStageFlags & STAGE_FLAG_CLOCK_STOPPED)) {
                        if (--gTimeLeftFrames < 0) {
                            gTimeLeftFrames = 59;
                            if (gTimeLeftMinutes == 0) {
                                if (gTimeLeftSeconds < 11) {
                                    SoundPlaySe(SE_TIME_COUNTDOWN);
                                }
                                if (gTimeLeftSeconds == 20) {
                                    SoundPlaySe(SE_TIME_WARNING);
                                }
                                if (gTimeLeftSeconds == 30) {
                                    SoundPlaySe(SE_TIME_WARNING);
                                }
                            }
                            if (--gTimeLeftSeconds < 0) {
                                gTimeLeftSeconds = 59;
                                if (--gTimeLeftMinutes < 0) {
                                    gTimeLeftFrames = 0;
                                    gTimeLeftSeconds = 0;
                                    gTimeLeftMinutes = 0;
                                    HudSetMessage(kTextTimeUp, 7, 180);
                                    PlayerStartDeath(&gPlayer, DEATH_BY_TIME);
                                    gStageFlags |= STAGE_FLAG_CLOCK_STOPPED;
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
                    if (!(gPadHeld & (PAD_L1 | PAD_R1 | PAD_L2 | PAD_R2))) {
                        HudSetMessage(kTextPause, 5, 1);
                    }
                }
                CameraFollowPlayer();
                MapDrawAll();
                PlayerDrawAll();
                ObjectDrawAll();
                GimmickDrawAll();
                if (!(gStageFlags & STAGE_FLAG_LESSON)) {
                    BackgroundDraw();
                    WaterDraw();
                    HudDraw();
                }
                if (!gGameRunning && (gPadPressed & PAD_SELECT)) {
                    switch (gStageFlags & STAGE_FLAG_MODE_MASK) {
                    default:
                        if (MenuRunMode(MENU_MODE_PAUSE_GAME, StageDrawFrozenFrame)) {
                            ReplayEndRecording(REPLAY_RESULT_ABORTED);
                            StaffRollFree();
                            MusicPlay(MUSIC_NONE);
                            SoundStopAllSe();
                            gStageFlags |= STAGE_FLAG_QUIT;
                            DrawSync(0);
                            return -1;
                        }
                        break;
                    case STAGE_FLAG_PRACTICE:
                        if (MenuRunMode(MENU_MODE_PAUSE_GAME, StageDrawFrozenFrame)) {
                            StaffRollFree();
                            MusicPlay(MUSIC_NONE);
                            SoundStopAllSe();
                            gStageFlags |= STAGE_FLAG_QUIT;
                            DrawSync(0);
                            return -1;
                        }
                        break;
                    case STAGE_FLAG_REPLAY:
                        if (MenuRunMode(MENU_MODE_PAUSE_REPLAY, StageDrawFrozenFrame)) {
                            StaffRollFree();
                            MusicPlay(MUSIC_NONE);
                            SoundStopAllSe();
                            gStageFlags |= STAGE_FLAG_QUIT;
                            DrawSync(0);
                            return -1;
                        }
                        break;
                    }
                }
                if (!(gStageFlags & STAGE_FLAG_RUNNING) && gStageEndTimer == 0) {
                    gStageEndTimer = 120;
                    if (!(gStageFlags & STAGE_FLAG_PLAYBACK_MASK)) {
                        ReplayEndRecording((gStageFlags & STAGE_FLAG_CLEARED) ? REPLAY_RESULT_CLEARED
                                                                              : REPLAY_RESULT_FAILED);
                    }
                    if (!(gStageFlags & STAGE_FLAG_MODE_MASK)) {
                        if (gStageFlags & STAGE_FLAG_CLEARED) {
                            if (gStageDefs[gStageIndex].exits[gPlayer.exitIndex] < 0) {
                                gStageEndTimer = 1;
                                gStageFlags |= STAGE_FLAG_ENDING;
                            }
                        } else if (gPlayer.lives == 0) {
                            gStageEndTimer = 150;
                            MusicFadeOut(1);
                        }
                    }
                }
            }
            /* ending of the normal game: the staff roll moves over the stage, which goes on without the player */
            if ((gStageFlags & (STAGE_FLAG_RUNNING | STAGE_FLAG_CLEARED | STAGE_FLAG_MODE_MASK | STAGE_FLAG_QUIT))
                    == STAGE_FLAG_CLEARED
                && gStageDefs[gStageIndex].exits[gPlayer.exitIndex] < 0) {
                SPRT upper[2];
                SPRT lower[2];
                RECT lineRect;
                DR_MODE drawMode[2];
                TILE tile[2];
                short rollX;
                u_short rollV;
                short isOddFrame;
                short step;
                short time;
                short oldTopLine;
                short h;

#ifdef DREAMCAST
                VmuLcdShowFish(0);
#endif
                rollX = gStaffRollRect.x;
                rollV = gStaffRollRect.y;
                for (i = 0; i < 2; i++) {
                    SetSprt(&upper[i]);
                    SetShadeTex(&upper[i], 1);
                    setXY0(&upper[i], (SCREEN_WIDTH - STAFF_ROLL_WIDTH) / 2, 0);
                    setWH(&upper[i], STAFF_ROLL_WIDTH, 0);
                    setUV0(&upper[i], (rollX - (rollX & 0xFFC0)) * 4, rollV);
                    upper[i].clut = gPlayTimeSeconds[1];
                    lower[i] = upper[i];
                    SetDrawMode(&drawMode[i], 0, 0, GetTPage(0, 2, rollX & 0xFFC0, rollV & 0xFF00), 0);
                    SetTile(&tile[i]);
                    setXY0(&tile[i], 0, 0);
                    setWH(&tile[i], SCREEN_WIDTH, SCREEN_HEIGHT);
                    SetShadeTex(&tile[i], 0);
                    SetSemiTrans(&tile[i], 1);
                    setRGB0(&tile[i], 0, 0, 0);
                }
                rollV &= 0xFF;
                step = STAFF_ROLL_START_STEP;
                topLine = 0;
                isOddFrame = 0;
                lineRect = gStaffRollRect;
                lineRect.h = 1;
                for (;;) {
                    DebugFrameStub(gGameRunning);
                    gStageFrameCount++;
                    gFrameCpuTime = VSync(1);
                    gFlipEnabled = 1;
                    time = VSync(0);
                    gFlipEnabled = 0;
                    gFrameTotalTime = time;
                    gDrawBufferIndex = (gDrawBufferIndex == 0);
                    ClearOTag(gOrderingTables[gDrawBufferIndex].ot, OT_LENGTH);
                    pad = gPadRaw;
                    gPadPressed = pad & ~gPadHeld;
                    gPadHeld = pad;
                    if (gPadPressed & PAD_START) {
                        break;
                    }
                    GimmickUpdateAll();
                    ObjectUpdateAll();
                    ConveyorPaletteUpdate();
                    EnemySpawnUpdate();
                    StageDraw();
                    oldTopLine = topLine;
                    if (step >= 0) {
                        if (isOddFrame == 0) {
                            if (++topLine >= STAFF_ROLL_WINDOW_LINES) {
                                topLine = 0;
                            }
                        }
                        if (oldTopLine != topLine) { /* load the line that comes in at the lower edge */
                            i = topLine + SCREEN_HEIGHT;
                            if (i >= STAFF_ROLL_WINDOW_LINES) {
                                i = topLine - (STAFF_ROLL_WINDOW_LINES - SCREEN_HEIGHT);
                            }
                            lineRect.y = gStaffRollRect.y + i;
                            if (step < STAFF_ROLL_IMAGE_LINES) {
                                LoadImage(&lineRect,
                                          &gStaffRollImage[step * STAFF_ROLL_BYTES_PER_LINE + TIM4_PIXEL_OFFSET]);
                            } else { /* the first line again */
                                LoadImage(&lineRect, gStaffRollImage + TIM4_PIXEL_OFFSET);
                            }
                        }
                        setRGB0(&tile[gDrawBufferIndex], STAFF_ROLL_SHADE, STAFF_ROLL_SHADE, STAFF_ROLL_SHADE);
                        h = STAFF_ROLL_WINDOW_LINES - topLine;
                        if (h < SCREEN_HEIGHT) { /* the window ends on the screen: go on at its start */
                            upper[gDrawBufferIndex].v0 = rollV + topLine;
                            upper[gDrawBufferIndex].h = h;
                            lower[gDrawBufferIndex].y0 = h;
                            lower[gDrawBufferIndex].h = SCREEN_HEIGHT - h;
                            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[OT_FRONT], &upper[gDrawBufferIndex]);
                            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[OT_FRONT], &lower[gDrawBufferIndex]);
                            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[OT_FRONT], &tile[gDrawBufferIndex]);
                            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[OT_FRONT], &drawMode[gDrawBufferIndex]);
                        } else {
                            upper[gDrawBufferIndex].v0 = rollV + topLine;
                            upper[gDrawBufferIndex].h = SCREEN_HEIGHT;
                            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[OT_FRONT], &upper[gDrawBufferIndex]);
                            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[OT_FRONT], &tile[gDrawBufferIndex]);
                            AddPrim(&gOrderingTables[gDrawBufferIndex].ot[OT_FRONT], &drawMode[gDrawBufferIndex]);
                        }
                    } else {
                        i = step * 2 + STAFF_ROLL_FADE_START;
                        if (i < 0) {
                            i = 0;
                        }
                        if (i >= STAFF_ROLL_SHADE) {
                            i = STAFF_ROLL_SHADE;
                        }
                        setRGB0(&tile[gDrawBufferIndex], i, i, i);
                        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[OT_FRONT], &tile[gDrawBufferIndex]);
                        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[OT_FRONT], &drawMode[gDrawBufferIndex]);
                    }
                    if (++isOddFrame >= 2) {
                        isOddFrame = 0;
                        if (++step >= STAFF_ROLL_END_STEP) {
                            break;
                        }
                        if (step == STAFF_ROLL_MUSIC_END_STEP) {
                            MusicFadeOut(0);
                        }
                    }
                }
                gStageRunFlags |= STAGE_RUN_COMPLETED;
            }
            SoundStopAllSe();
            SetDispMask(0);
            DrawSync(0);
            CameraSaveRatio();
            if (!(gStageFlags & STAGE_FLAG_PLAYBACK_MASK)) {
                ReplayEndRecording((gStageFlags & STAGE_FLAG_CLEARED) ? REPLAY_RESULT_CLEARED : REPLAY_RESULT_FAILED);
                if ((gStageFlags & (STAGE_FLAG_CLEARED | STAGE_FLAG_QUIT)) == STAGE_FLAG_CLEARED) {
                    StageDef *stage = &gStageDefs[gStageIndex];
                    short difference;

                    difference = gTimeLeftMinutes - stage->bestMinutes;
                    if (difference == 0) {
                        difference = gTimeLeftSeconds - stage->bestSeconds;
                        if (difference == 0) {
                            difference = gTimeLeftFrames - stage->bestFrames;
                        }
                    }
                    if (difference >= 0) {
                        stage->bestMinutes = gTimeLeftMinutes;
                        stage->bestSeconds = gTimeLeftSeconds;
                        stage->bestFrames = gTimeLeftFrames;
                    }
                }
            }
            StaffRollFree();
            if (gStageFlags & (STAGE_FLAG_MODE_MASK | STAGE_FLAG_QUIT)) {
                break;
            }
            gStageRunFlags |= STAGE_RUN_RETRY;
            if (gStageFlags & STAGE_FLAG_CLEARED) {
                StageDef *stage = &gStageDefs[gStageIndex];
                short picture;
                short exit;

                exit = gPlayer.exitIndex;
                stage->clearedExits |= 1 << exit;
                i = stage->exits[exit];
                if (i < 0) {
                    break;
                }
                picture = gStageDefs[gStageIndex].exitPictures[exit];
                fadeSpeed = gStageIndex;
                if (picture != 0) {
                    ScreenClear();
#ifdef DREAMCAST
                    VmuLcdShowFish(0);
#endif
                    switch (picture) {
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
                    fadeSpeed = 1;
                    gStageMusic = MUSIC_NOT_LOADED;
                }
                gStageIndex = i;
                gStageRunFlags = 0;
            } else if (--gPlayer.lives == -1) {
                break;
            }
        }
    }
    StaffRollFree();
    MusicPlay(MUSIC_NONE);
    SoundStopAllSe();
    if (!(gStageFlags & STAGE_FLAG_MODE_MASK)) {
        GameOverRun();
        SetDispMask(0);
        ScreenClear();
        RankingEnter(gPlayTimeMinutes, gPlayTimeSeconds[0], gPlayTimeFrames,
                     (gStageRunFlags & STAGE_RUN_COMPLETED) ? -1 : gStageDefs[gStageIndex].fieldNumber);
        SetDispMask(0);
        ScreenClear();
    }
    DrawSync(0);
    return 0;
}

/* Game over screen: three pictures in turn, 8 frames each, with an XA track.
   Ends after GAME_OVER_FRAMES or with START. */
void GameOverRun(void) {
    RECT r;
    SPRT spr[2];
    DR_MODE drawMode[2];
    short i;
    short frame;
    short timer;
    int picture;
    short (*positions)[2];
    int *file; /* offsets of the TIMs */

#ifdef DREAMCAST
    VmuLcdShowFish(VMU_GAME_OVER_FRAMES);
#endif
    SetDispMask(0);
    ScreenClear();
    file = FileLoad(sGameOverFileName, 0);
    for (i = 0; i < GAME_OVER_PICTURES; i++) {
        r.x = kGameOverImagePos[i][0];
        r.y = kGameOverImagePos[i][1];
        r.w = GAME_OVER_WIDTH;
        r.h = SCREEN_HEIGHT;
        LoadImage(&r, (char *)file + file[i] + TIM16_PIXEL_OFFSET);
    }
    FileRelease(file);
    ScreenSetup(GAME_OVER_WIDTH);
    gDrawEnvs[1].isbg = 0;
    gDrawEnvs[0].isbg = 0;
    gDrawBufferIndex = 0;
    ClearOTag(gOrderingTables[0].ot, OT_LENGTH);
    ClearOTag(gOrderingTables[1].ot, OT_LENGTH);
    XaPlayTrack(XA_GAME_OVER);
    SetDispMask(1);
    frame = 0;
    timer = 0;
    gPadHeld = -1;
    do {
        FrameStart();
        timer++;
        gPadPressed = gPadRaw & ~gPadHeld;
        gPadHeld = gPadRaw;
        if (timer >= GAME_OVER_PICTURES * 8) {
            timer = 0;
        }
        picture = timer >> 3;
        SetSprt(&spr[gDrawBufferIndex]);
        SetShadeTex(&spr[gDrawBufferIndex], 1);
        setXY0(&spr[gDrawBufferIndex], 0, 0);
        positions = kGameOverImagePos;
        setWH(&spr[gDrawBufferIndex], GAME_OVER_WIDTH, SCREEN_HEIGHT);
        setUV0(&spr[gDrawBufferIndex], 0, 0);
        SetDrawMode(&drawMode[gDrawBufferIndex], 0, 0, GetTPage(2, 0, positions[picture][0], positions[picture][1]), 0);
        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[OT_LENGTH - 2], &spr[gDrawBufferIndex]);
        AddPrim(&gOrderingTables[gDrawBufferIndex].ot[OT_LENGTH - 2], &drawMode[gDrawBufferIndex]);
        if (gPadPressed & PAD_START) {
            break;
        }
    } while (++frame < GAME_OVER_FRAMES);
    DrawSync(0);
    SetDispMask(0);
    XaPlayTrack(XA_NONE);
}

/* The debug functions are empty in the release version. */
void DebugPrintf(const char *format, ...) {
}

/* called when a stage is loaded */
void DebugStubStageStart(void) {
}

/* called at the start of each frame with gGameRunning */
void DebugFrameStub(short unused) {
}

/* DebugEmptyStub1 to 4 are never called */
void DebugEmptyStub1(void) {
}

void DebugEmptyStub2(void) {
}

void DebugEmptyStub3(void) {
}

void DebugEmptyStub4(void) {
}

/* Ends the frame and starts the next one, see FrameStart. Never called. */
void FrameSwap(void) {
    DebugFrameStub(gGameRunning);
    FrameStart();
}

/* Stops the program after an error that cannot be repaired: the write to an
   address without memory raises an exception, else the loop never ends. */
void FatalError(void) {
#ifdef DREAMCAST
    PlatformFatalError();
#else
    *(short *)-2 = 0;
#endif
    for (;;) {
    }
}

/* Waits for the next VSync with the swap of the buffers enabled. Returns the
   result of VSync(0). */
short FrameFlipWait(void) {
    short time;

    gFlipEnabled = 1;
    time = VSync(0);
    gFlipEnabled = 0;
    return time;
}

/* Draw callback of the pause menus: a frame of the stage without any update. */
void StageDrawFrozenFrame(void) {
    DebugFrameStub(gGameRunning);
    FrameStart();
    CameraFollowPlayer();
    StageDraw();
}
