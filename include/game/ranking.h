/* Ranking with the name entry, and the pictures shown at some exits:
   src/menu/ranking.c, src/ending/exit_picture.c. */
#ifndef GAME_RANKING_H
#define GAME_RANKING_H

#include "psyq/libgpu.h"
#include "game/util.h"

/* ---- Ranking ---- */

#define RANKING_SIZE 5
#define RANKING_NAME_LENGTH 6

/* 0xC bytes. Instances: gRanking[RANKING_SIZE], kDefaultRanking */
typedef struct {
    u_char name[RANKING_NAME_LENGTH]; /* 0x0 codes of the game font, 0 = empty */
    u_short fieldNumber;              /* 0x6 field reached */
#define RANKING_FIELD_COMPLETED 0xFF /* the whole game */
    u_char minutes; /* 0x8 play time */
    u_char seconds; /* 0x9 */
    u_char frames;  /* 0xA 1/60 s */
} RankingEntry;

/* 3 bytes, passed by value */
typedef struct {
    u_char minutes;
    u_char seconds;
    u_char frames;
} RankingTime;

extern RankingEntry gRanking[];
extern RankingEntry kDefaultRanking[];

void RankingInitDefaults(void);
short RankingShow(void);
short RankingEnter(u_char minutes, u_char seconds, u_char frames, int fieldNumber);
int RankingUpdate(short viewOnly);
void RankingUpdateDuringMovie(void);
void RankingDraw(void);
void RankingLoadBackground(void);
void RankingDrawBackground(void);
void RankingDrawTable(int x, int y);
void RankingDrawRow(short index, short x, short y, short colorShift);
void RankingDrawText(short x, short y, short *text);
short RankingCompareTime(RankingTime a, RankingTime b);
short RankingCompareResult(short fieldA, short fieldB, RankingTime timeA, RankingTime timeB);

extern short gRankingOwnIndex;  /* row of the own result, -1 = none */
extern short gRankingOwnField;  /* its field number */
extern short gRankingColorPhase; /* 0-4, colors of the own row */
extern short gRankingPlaces[];  /* [RANKING_SIZE] place shown in each row; the same for equal results */

/* packets: one array for each frame buffer */
#define RANKING_SPRITE_MAX 0x100
#define RANKING_DRAW_MODE_MAX 32
extern SPRT **gRankingSprites;
extern DR_MODE **gRankingDrawModes;
extern short gRankingSpriteCount;
extern short gRankingDrawModeCount;
extern TILE gRankingBoxTiles[]; /* [2] */

/* place in the game font: "1ST" ..., 8 bytes. Instances: kRankingPlaceNames[RANKING_SIZE] */
typedef struct {
    short text[4];
} RankingPlaceName;

extern RankingPlaceName kRankingPlaceNames[];
extern u_short kTextCleared[];   /* "CL" for RANKING_FIELD_COMPLETED */
extern u_short kRankingColon[];
extern u_short kRankingPeriod[];
extern char kRankingPictureFile[]; /* "\\REG.BIN;1" */

/* ---- Name entry ---- */

/* selected character as a rotating quad, 0x54 bytes. Instance: gNameEntryGlyph */
typedef struct {
    short angle;
    POLY_FT4 quads[2]; /* 0x4 [0] character, [1] its shadow */
} NameEntryGlyph;

extern NameEntryGlyph gNameEntryGlyph;
extern Vec2s kNameEntryGlyphPos[]; /* [8] [0]: game completed, else own row + 1 */

void NameEntryReset(void);
void NameEntryInput(short pressed);
void NameEntryDrawGlyph(short x, short y);
Vec2s NameEntryRotatePoint(Vec2s point, short angle);

extern u_char kNameEntryChars[];
#define NAME_ENTRY_DELETE 0x27 /* index of kNameEntryChars */
#define NAME_ENTRY_END 0x28
extern short gNameEntryChar;      /* selected character, index of kNameEntryChars */
extern short gNameEntryPos;       /* characters entered */
extern short gNameEntryPrevGlyph; /* character shown while it shrinks */
extern short gNameEntryGlyphAnim; /* low byte: frames left; bit 15: the old character shrinks */
extern short gNameEntryFinished;  /* 0xFF after NAME_ENTRY_END: no more input */
extern short gNameEntryEndTimer;  /* frames since then */
extern short gNameEntryDone;      /* ends the movie of the ending */

/* ---- TIM files as read by TimLoadPacked and the exit pictures ---- */

typedef struct {
    u_int id;        /* 0x00 0x10 */
    u_int flags;     /* 0x04 bit 3: has a CLUT */
    u_int blockSize; /* 0x08 first block: CLUT or picture */
    short x, y;      /* 0x0C place in VRAM */
    short w, h;      /* 0x10 */
} TimHeader; /* 0x14 bytes */

/* TIM with 256 colors */
typedef struct {
    TimHeader header;    /* 0x000 */
    u_short clut[256];   /* 0x014 */
    u_int imageSize;     /* 0x214 */
    short imageX, imageY; /* 0x218 */
    u_short imageW, imageH; /* 0x21C */
    u_short pixels[1];   /* 0x220 */
} Tim8;

/* block of a TIM */
typedef struct {
    u_int size;   /* 0x0 */
    short x, y;   /* 0x4 */
    short w, h;   /* 0x8 */
} TimBlock; /* 0xC bytes */

/* ---- Exit pictures (exit_picture.c) ---- */

/* 8 bytes. Instances: kExitPictures[5] */
typedef struct {
    char *fileName;    /* 0x0 "\\MUSIC\\EX_A.BIN;1" ... */
    short waitTime;    /* 0x4 frames; the caption blinks in the last 64 */
    short scrollSpeed; /* 0x6 lines per frame; negative: starts at the lower edge */
} ExitPictureDef;

int ExitPictureShow(int index);
void ExitPictureLoad(short index);

extern ExitPictureDef kExitPictures[];
extern short kExitPictureStrips[4][4]; /* texture page, x and y in the picture, width; one column for each sprite */
extern short kExitPictureStripY[];     /* [4] */
extern short kExitPictureCaptionTPages[]; /* additive, subtractive */
extern short gExitPictureWidth;  /* VRAM units */
extern short gExitPictureHeight;
extern short gExitPictureStripHeight;
extern short gExitCaptionWidth;  /* VRAM units */
extern short gExitCaptionHeight; /* two layers */
extern short gExitCaptionLayerHeight;

#endif /* GAME_RANKING_H */
