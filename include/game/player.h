/* The player and the fishing line ("rope"): src/player/, src/rope/. */
#ifndef GAME_PLAYER_H
#define GAME_PLAYER_H

#include "psyq/libgpu.h"
#include "game/util.h"

/* corner of the line, 0x10 bytes. Instances: Player.ropeNodes */
typedef struct {
    short x, y;         /* 0x0 map pixels */
    short prevX, prevY; /* 0x4 position at the last solve */
    short flags;        /* 0x8 ROPE_NODE_* */
#define ROPE_NODE_ANGLE_MASK 0x00FF /* node 0 only: angle of the lure, 0x100 = full turn, steps of 4, 0 = right */
#define ROPE_NODE_SIDE_VALUE 0x0010 /* ROPE_NODE_SIDE for ROPE_NODE_SIDE_KNOWN */
#define ROPE_NODE_SIDE_KNOWN 0x0020 /* a node before this one was removed in this frame: RopeFindCorner takes
                                       its side */
#define ROPE_NODE_PAIR 0x00C0       /* both bits: this node and the next stand at the same corner, the segment
                                       between them counts 1 pixel */
#define ROPE_NODE_CAN_SPLIT 0x0080  /* alone: the node can still be split into such a pair */
#define ROPE_NODE_IS_SPLIT 0x0040
#define ROPE_NODE_SHAPE_MASK 0x0700 /* bits 5-7 of the tile shape, only written */
#define ROPE_NODE_BESIDE 0x1000     /* the node is left or right of its tile, not above or below */
#define ROPE_NODE_SIDE 0x2000       /* side on which the line bends (RopeSegmentSide) */
#define ROPE_NODE_MOVED 0x4000      /* moved in this frame: the length must be computed again */
#define ROPE_NODE_WRAPPED 0x8000    /* bent around the corner of a tile */
    u_char length;      /* 0xA length of the segment to the next node */
    u_char tileAttr;    /* 0xB attribute of the tile the node touches */
    short contactX, contactY; /* 0xC solid pixel the node touches */
} RopeNode;

#define ROPE_NODE_MAX 16

/* First part of Player and Object, 0x1C bytes: what the box moves
   (collision.h) use and change. For copies on the stack. */
typedef struct {
    short flags;
    short footSink;
    int x, y;
    int vx, vy;
    short halfWidth, halfHeight;
    short boxOffsetY;
    short floorAttr;
} BoxBody;

/* The player, 0x5B8 bytes. Instance: gPlayer.
   The part up to floorAttr is a BoxBody. */
typedef struct Player {
    short flags;           /* 0x000 PLAYER_* */
#define PLAYER_FACING_LEFT 0x0001
#define PLAYER_ON_GROUND 0x0002     /* while dying: lies on the floor */
#define PLAYER_WALKING 0x0004       /* walk input or speed on the ground */
#define PLAYER_AT_LADDER_TOP 0x0010 /* may step off sideways */
#define PLAYER_LADDER_ODD 0x0020    /* meant as parity of the ladder length; never set or read */
#define PLAYER_PUSH_RIGHT 0x0040    /* = HIT_CEILING_SLOPE_RIGHT: a ceiling slope pushes to the right */
#define PLAYER_PUSH_LEFT 0x0080     /* = HIT_CEILING_SLOPE_LEFT */
#define PLAYER_SLOPE_MASK 0x0F00    /* HIT_SLOPE_* of the floor */
#define PLAYER_SLOPE_GENTLE 0x0500  /* HIT_SLOPE_RIGHT | HIT_SLOPE_LEFT */
#define PLAYER_SLOPE_STEEP 0x0A00   /* HIT_SLOPE_RIGHT_STEEP | HIT_SLOPE_LEFT_STEEP */
#define PLAYER_ON_LEDGE 0x1000      /* hangs on a ledge or climbs it */
#define PLAYER_ON_LADDER 0x2000
#define PLAYER_ACTIVE 0x8000        /* without it there is no update and no drawing */
    short footSink;        /* 0x002 minus the depth of the feet in a slope tile, from the last box move */
    int x, y;              /* 0x004 centre in the map, 24.8 fixed point */
    int vx, vy;            /* 0x00C speed per frame, 24.8 */
    short halfWidth;       /* 0x014 contact box: half size ... */
    short halfHeight;      /* 0x016 */
    short boxOffsetY;      /* 0x018 ... and centre relative to y */
    short floorAttr;       /* 0x01A attribute of the floor tile (gPlayerGroundType is this address) */
    short inputHeld;       /* 0x01C PLAYER_INPUT_* (gPlayerPadHeld is this address) */
#define PLAYER_INPUT_UP 0x0001
#define PLAYER_INPUT_RIGHT 0x0002
#define PLAYER_INPUT_DOWN 0x0004
#define PLAYER_INPUT_LEFT 0x0008
#define PLAYER_INPUT_DIRECTIONS 0x000F
#define PLAYER_INPUT_JUMP 0x0010       /* PAD_CANCEL */
#define PLAYER_INPUT_CAST 0x0020       /* PAD_CONFIRM: cast in the direction held */
#define PLAYER_INPUT_CAST_UP 0x0100    /* shoulder buttons, diagonal cast: R1 = up + right, R2 = right + down, */
#define PLAYER_INPUT_CAST_RIGHT 0x0200 /* L1 = up + left, L2 = down + left */
#define PLAYER_INPUT_CAST_DOWN 0x0400
#define PLAYER_INPUT_CAST_LEFT 0x0800
#define PLAYER_INPUT_CAST_ANY 0x0F20
    short inputPressed;    /* 0x01E the same, newly pressed */
    short bodyFrame;       /* 0x020 PLAYER_FRAME_*, index of kPlayerBodyCels */
    short armFrame;        /* 0x022 index of kPlayerArmCels: bodyFrame or PLAYER_FRAME_AIM + aimIndex */
    short loadedBodyFrame; /* 0x024 frame that is in VRAM, -1 = none */
    short loadedArmFrame;  /* 0x026 */
    short animTimer;       /* 0x028 walk phase (0-0x7FF) on the ground, frames in the air otherwise */
    short crouchTimer;     /* 0x02A 0 = upright; counts up to 4 while DOWN is held, else down;
                              set to 6 or 8 after a ladder, ledge or stun */
    short crouchPull;      /* 0x02C upward pull of the line collected while crouching (down to -0x1800) */
    short walkDelay;       /* 0x02E frames left in which UP or DOWN blocks walking, 8 while standing */
    short ledgeTimer;      /* 0x030 progress of the ledge climb (0-0x2F); else frames until the next grab */
    short pad32;
    int airSpeedLimit;     /* 0x034 highest speed that steering in the air can reach */
    short pixelX, pixelY;  /* 0x038 x and y in pixels */
    int ropePullX, ropePullY; /* 0x03C speed added by the stretched line */
    int prevVx, prevVy;    /* 0x044 speed at the start of the frame */
    short slopeStickBits;  /* 0x04C slope bits kept while slopeStickTimer runs */
    short slopeStickTimer; /* 0x04E frames in which the player still stands after leaving a steep slope */
    short deathTimer;      /* 0x050 not 0: dying, frames left of this part */
    short deathMode;       /* 0x052 DEATH_MODE_* */
#define DEATH_MODE_FALL_OVER 0
#define DEATH_MODE_CRUSHED 1
#define DEATH_MODE_AT_ONCE 2       /* only ends the stage; never set */
#define DEATH_MODE_FLUTTER 0xFF    /* second part of the first two: flies away in a zigzag */
    short deathAnimTimer;  /* 0x054 */
    short deathAnimStep;   /* 0x056 step in kDeathBodyFrames */
    short crushHeight;     /* 0x058 height that is left when crushed, 0x20 down to 8 */
    short flutterFlags;    /* 0x05A FLUTTER_* */
#define FLUTTER_DOWN 0x0001    /* vy grows */
#define FLUTTER_FIRST 0x0002   /* first swing, only written */
    short doorTimer;       /* 0x05C frame of the door sequence (1-PLAYER_DOOR_FRAMES), 0 = not in a door */
    short exitIndex;       /* 0x05E door taken, index of StageDef.exits */
    short hitCooldown;     /* 0x060 frames until the player can be hit again */
    short stunTimer;       /* 0x062 frames of stun left */
    short stunKind;        /* 0x064 PLAYER_HIT_* */
#define PLAYER_HIT_DAZE 0
#define PLAYER_HIT_PANIC 1             /* thrown over, runs in panic */
#define PLAYER_HIT_FROM_LEFT 0x8000    /* only in the argument of PlayerKnockOut: pushes to the right */
    short slopeSlideBoost; /* 0x066 set to 0x80 by running on a steep slope: slides faster;
                              falls while LEFT or RIGHT is held */
    short tumbleDirection; /* 0x068 fast flight: quarter of the direction 1-4, 0 = none */
    short depthOffset;     /* 0x06A depth while going through a door, 0 to -5 */
    /* the line */
    short ropeState;       /* 0x06C ROPE_* */
#define ROPE_DIR_MASK 0x0007      /* direction of the hook, eighths: 0 right, 2 down, 4 left, 6 up */
#define ROPE_LET_GO 0x0080        /* set by death, hits and doors: releases the hook */
#define ROPE_NO_REHOOK 0x0100     /* no new hook while the line comes in */
#define ROPE_BREAK_WANTED 0x0200  /* set by the solver, RopeCheckBreak makes ROPE_BROKEN of it */
#define ROPE_ANCHOR_MOVED 0x0400  /* the hooked tile moved */
#define ROPE_BROKEN 0x0800        /* line torn, the lure falls alone */
#define ROPE_CAST_WANTED 0x1000   /* cast button pressed */
#define ROPE_FLYING 0x2000        /* the lure flies */
#define ROPE_HOOKED 0x4000        /* the lure holds a wall or an object */
#define ROPE_OUT 0x8000           /* the line is out; alone: it is being drawn in */
    short unk6E;           /* 0x06E cleared at the start and at a cast, never read */
    short castInput;       /* 0x070 inputHeld when the cast was requested */
    short castStepX, castStepY; /* 0x072 fraction counters of the flying lure */
    short castTimer;       /* 0x076 frames since the cast (to 0x20), then back to 0 after the line is in */
    short aimIndex;        /* 0x078 direction of the arms: 0-31 (0 back, 8 up, 16 forward) or PLAYER_AIM_* */
#define PLAYER_AIM_LADDER 0x20
#define PLAYER_AIM_LEDGE 0x21
    short reelFrames;      /* 0x07A frames the line length has been changing; bit 2 shakes the arms */
    short hookTarget;      /* 0x07C ROPE_TARGET_OBJECT | index in gObjects, 0 = none */
#define ROPE_TARGET_OBJECT 0x1000  /* the functions that remove an object compare it with
                                      &gObjects[hookTarget] without taking this bit off (bug of the
                                      original): the line never lets go there */
    short hookPullScale;   /* 0x07E pull of the hooked object on the player, 0x800 = full */
    short catchProgress;   /* 0x080 0x200 down to 0 while a caught object is brought in (gPlayerCatchProgress) */
    short hookOffsetX, hookOffsetY; /* 0x082 hook relative to the hooked object */
    short lostLureAngle;   /* 0x086 bit 15: a torn-off lure falls, low byte: its angle */
    int lostLureX, lostLureY; /* 0x088 28.4 */
    short lostLureSpin;    /* 0x090 turn per frame */
    short lostLureVx, lostLureVy; /* 0x092 */
    short overstretch;     /* 0x096 grows while the line is stretched too far; at 0x40 it breaks */
    short ropeLength;      /* 0x098 length along the nodes */
    short ropeRestLength;  /* 0x09A length without tension, changed by reeling: at most ROPE_REST_LENGTH_MAX,
                              below 0 only with an object */
    short reelInput;       /* 0x09C direction input of the last frame while hooked */
    short reelHoldTime;    /* 0x09E frames it has been held (to 8) */
    short armX, armY;      /* 0x0A0 map pixel where the arms are attached */
    short ropeNodeCount;   /* 0x0A4 index of the last bend, at most 14; node [count + 1] is the end at the player */
    RopeNode ropeNodes[ROPE_NODE_MAX]; /* 0x0A6 [0] hook end of the lure, [1] its line end */
    short pad1A6;
    int score;             /* 0x1A8 at most SCORE_MAX */
#define SCORE_MAX 999999
    short lives;           /* 0x1AC lives left, at most LIVES_MAX; -1 = game over */
#define START_LIVES 8
#define LIVES_MAX 99
    short pad1AE;
    /* packets, one set for each frame buffer */
    POLY_FT4 bodyPolys[2];     /* 0x1B0 */
    POLY_FT4 armPolys[2];      /* 0x200 */
#define ROPE_LINE_MAX 24
    LINE_F2 ropeLines[2][ROPE_LINE_MAX]; /* 0x250 */
    DR_MODE lureDrawModes[2];  /* 0x550 */
    SPRT lureBodySprites[2];   /* 0x568 */
    SPRT lureHookSprites[2];   /* 0x590 */
} Player;

extern Player gPlayer;

/* parts of gPlayer that some functions read under a name of their own */
extern u_short gPlayerGroundType[];  /* .floorAttr */
extern short gPlayerPadHeld[];       /* .inputHeld */

/* declared by the callers:
     gPlayerCatchProgress (.catchProgress, short): scalar in boss_update.c and enemy_update.c, array in object.c */

/* Player.bodyFrame. In brackets: number of frames */
#define PLAYER_FRAME_WALK 0x00         /* [8] */
#define PLAYER_FRAME_STAND 0x08
#define PLAYER_FRAME_JUMP 0x0B         /* [4] in the air, by animTimer */
#define PLAYER_FRAME_TUMBLE 0x0F       /* [4] fast flight, by tumbleDirection - 1 */
#define PLAYER_FRAME_CROUCH_HALF 0x13
#define PLAYER_FRAME_CROUCH 0x14
#define PLAYER_FRAME_LEDGE 0x15        /* [6] by ledgeTimer */
#define PLAYER_FRAME_LADDER 0x1B       /* [8] by the height on the ladder; kLadderTopFrames has the 4 after them */
#define PLAYER_FRAME_CAST 0x2B         /* [8] cast forward or down */
#define PLAYER_FRAME_CAST_BACK 0x33    /* [8] cast backward or up */
#define PLAYER_FRAME_AIM 0x3B          /* [32] arms by aimIndex; the body has 4 more sets, by tumbleDirection */
#define PLAYER_FRAME_DOOR 0xDB         /* [19] every 8 frames of the door sequence */
#define PLAYER_FRAME_NONE 0xEE         /* nothing is drawn */
#define PLAYER_FRAME_DEATH_FIRST 0xEF  /* the others are in kDeathBodyFrames */
#define PLAYER_FRAME_CRUSHED 0xF5
#define PLAYER_FRAME_DAZED_UP 0xF6
#define PLAYER_FRAME_DAZED_DOWN 0xF7
#define PLAYER_FRAME_DAZED_FLOOR 0xF8
#define PLAYER_FRAME_PANIC 0xF9        /* [4] */
#define PLAYER_FRAME_FLUTTER 0xFD      /* [3] */

/* speeds: 1/256 pixel per frame */
#define PLAYER_GRAVITY 0x48     /* added to vy in each frame */
#define PLAYER_MAX_FALL_SPEED 0x600
#define PLAYER_JUMP_SPEED 0x400
#define PLAYER_RUN_SPEED 0x1E0  /* highest speed by walking or by steering in the air */

/* times in frames */
#define PLAYER_DOOR_FRAMES 0xC0
#define PLAYER_DEATH_FRAMES 0x3C   /* first part of the death sequence */
#define PLAYER_FLUTTER_FRAMES 0x78 /* second part */
#define PLAYER_STUN_FRAMES 0x78
#define PLAYER_HIT_COOLDOWN 0x3C   /* no second hit */

#define PLAYER_BELOW_MAP 0xE0 /* pixels below the map where the player dies */

#define ROPE_REST_LENGTH_MAX 0x70 /* longest line by reeling out */
#define ROPE_CAST_LENGTH 0x68     /* the lure flies until the line has this length */

/* ---- State ---- */

extern u_short gPlayerInputHeld;    /* PLAYER_INPUT_*; cleared while stunned */
extern short gPlayerInputPressed;
extern short gDoorAngle;            /* door in use: 0 to 0xF0 open, -1 = no door is drawn */
extern short gDoorPixelX, gDoorPixelY; /* its upper left corner in the map */

/* ---- player.c, player_state.c, player_draw.c ---- */

void PlayerUpdate(Player *player);
void PlayerUpdateDoor(Player *player);
void PlayerUpdateDeath(Player *player);
void PlayerKnockOut(Player *player, short hit, short speed);
void PlayerInit(Player *player);
int PlayerLeaveLadder(Player *player, int oldY);
void PlayerDraw(Player *player);
void PlayerLoad(void);
void PlayerDrawAll(void);

/* type argument of PlayerStartDeath */
#define DEATH_BY_ENEMY 0   /* 1 does the same; also used for spikes */
#define DEATH_BY_FALL 2    /* below the map, no sound */
#define DEATH_BY_CRUSH 3
#define DEATH_BY_TIME 4

/* ---- player_rope.c ---- */

/* (short x, short y, short facingLeft); no parameters here because callers pass int values: */
#ifdef DREAMCAST /* the SH-4 code needs the conversion in the caller */
void PlayerPlaceAtStart(short x, short y, short facingLeft);
#else
void PlayerPlaceAtStart();
#endif
void PlayerStartDeath(Player *player, short type);
void DoorStartOpening(short x, short y);
/* switches 3 cells of a row of the door (gMapBackCells) to the open door, 0x2A lines further down in the texture */
#define DOOR_ROW_OPEN(cells) \
    (MAP_CELL_V(&(cells)[0]) += 0x2A, MAP_CELL_V(&(cells)[1]) += 0x2A, MAP_CELL_V(&(cells)[2]) += 0x2A)
void PlayerUpdateMain(void);
void PlayerMaskHeldPad(void);

/* hud.c */
void PlayerAddScore(Player *player, short points);
/* (Player *player, short count); no parameters here because callers pass int values: */
#ifdef DREAMCAST /* the SH-4 code needs the conversion in the caller */
void PlayerAddLives(Player *player, short count);
#else
void PlayerAddLives();
#endif

/* ---- Line: player_rope.c ---- */

void RopeInitMain(void);
void RopeUpdateMain(void);
void PlayerUpdateRope(Player *player); /* the line for one frame: cast, flight, hooked, drawing in */
void RopeInit(Player *player);
void RopeDetachLure(Player *player);
void RopeDropLure(Player *player);
int RopeCheckBreak(Player *player);
void RopeRelease(Player *player);
void RopeSolveAndRelease(Player *player);
void RopeDraw(Player *player);
void LureDraw(Player *player, short x, short y, short angle, short direction, short otIndex);

/* ---- Line solver: rope.c ---- */

int RopeUpdate(Player *player, int angle);
int RopeUpdateAnchors(Player *player, short angle);
short RopeFindCorner(Player *player, RopeNode *node, short *hit, short *out);
int RopeSegmentSide(RopeNode *node, int x, int y);
int RopeSegmentSideUnused(RopeNode *node, int x, int y);
short RopeProbeLure(u_short *pos, short angle, short *out);
short MapTraceLine(short x0, short y0, short x1, short y1, short *out);

#define ROPE_STEP_BUDGET 0x100
extern short gRopeStepBudget;     /* work left for the line in this frame, starts at ROPE_STEP_BUDGET */
#ifndef DREAMCAST
extern short gRopeStepBudget_abs; /* the same variable, for RopeUpdateAnchors (not through $gp) */
#else
#define gRopeStepBudget_abs gRopeStepBudget
#endif

/* ---- Graphics ---- */

/* cel of a sheet: a sheet has an 8-byte header, then these entries, 0xC bytes */
typedef struct {
    RECT rect;      /* 0x0 x, y: signed drawing offset; w, h: size */
    int dataOffset; /* 0x8 pixels, offset in the sheet; negative: the low 16 bits name the entry with the same pixels */
} PlayerCel;

extern int *gPlayerGfxFile;  /* U3PLY.BIN: offsets of the body cels, arm cels and lure image */
extern char *gPlayerBodyCels;
extern char *gPlayerArmCels;
extern char *gPlayerHookImage; /* TIM of the lure sprites */
extern short gPlayerClutX, gPlayerClutY; /* palettes in VRAM */
extern short gHookClutX, gHookClutY;

extern POLY_FT4 gDoorLeafPolys[]; /* [2] */
extern POLY_FT4 gDoorEdgePolys[]; /* [2] narrow edge of the door */

/* part of a lure sprite, 0x10 bytes */
typedef struct {
    short x, y;     /* 0x0 drawing offset */
    u_short u, v;   /* 0x4 */
    u_short w, h;   /* 0x8 */
    u_short padC[2]; /* 0xC 2 and the number of the next entry, not read */
} LureCell;

extern LureCell kLureBodyCells[]; /* [32] angles */
extern LureCell kLureHookCells[]; /* [8] directions */

/* ---- Tables ---- */

extern short kPlayerBodyCels[];       /* [256] cel of each body frame, -1 = nothing */
extern short kPlayerArmCels[];        /* [256] cel of each arm frame, -1 = nothing */
extern short kPlayerArmOffsets[][2];  /* [121] place of the arms for each body cel */
extern short kDoorAnglePhases[];      /* [19] gDoorAngle for every 8 frames of the door sequence; -1 opens, -2 closes */
extern short kDoorPlayerDepth[];      /* [19] depthOffset, the same way */
extern short kDeathFrameSpeed[][6];   /* [2] on the ground, in the air: speed of each animation step */
extern short kDeathBodyFrames[][6];   /* [2] body frames of these steps */
extern short kSlideAccel[];           /* [32], used: the first 16, by slope bits, on slippery ground */
extern short kLedgeClimbStep[2][6][2]; /* up, down: x, y (1/256 pixel) at each phase change */
extern short kLedgeHandOffset[][2];   /* [20], used: 6 climb phases facing right, 6 facing left; place of the hand */
extern short kLadderTopFrames[];      /* [16] body frame near the ladder top, by distance */
extern short kLedgeHangOffsetY[2][32]; /* by side and tile shape */
extern const char kRopeErrorText[16]; /* debug text for a failure of the solver */
/* directions of the cast are eighths as in ROPE_DIR_MASK */
extern short kPadToDirection[];       /* [32], used: the first 16, by the direction bits of the pad; -1 = none */
extern u_short kCastStartAngle[];     /* [8] first angle of the lure (ROPE_NODE_ANGLE_MASK) by direction */
extern u_short kDirectionX[];         /* [8] step of one pixel by direction */
extern u_short kDirectionY[];
extern u_short kStepToDirection[];    /* [12] direction by (x + 1) | (y + 1) << 2 */
extern Vec2s kRodTipOffset[];         /* [34] rod tip relative to armX, armY for each aimIndex */
extern Vec2s gLureEyeOffsets[];       /* [32] line end relative to the lure centre, by angle; radius 14 */
extern u_short kLureOffsets[][2];     /* [64] vector from the hook end to the line end of the lure, by angle; 12 long */
extern short kRopeOutlineModes[];     /* [32] quadrant in which RopeFindCorner follows the outline, by
                                         direction | side */
extern u_short kCornerOffsetX[];      /* [8] step from a corner to the free point beside it, by mode | side << 2 */
extern u_short kCornerOffsetY[];
extern u_short kRopeDirectionOrder[]; /* [16] position of each direction code on the circle */
extern const short kDiagonalStepX[4]; /* directions 1, 3, 5, 7: always 0 */
extern const short kDiagonalStepY[4]; /* 1, 1, -1, -1 */

#endif /* GAME_PLAYER_H */
