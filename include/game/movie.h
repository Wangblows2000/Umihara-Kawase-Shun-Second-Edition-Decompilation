/* Movies: the logo at the start (XING119.STR) and the television in the ending
   (TV.STR): src/movie/. */
#ifndef GAME_MOVIE_H
#define GAME_MOVIE_H

#include "psyq/libgpu.h"
#include "psyq/libcd.h"

#define MOVIE_TIMEOUT 0x800000 /* tries before a wait loop gives up */
#define MOVIE_RING_SECTORS 32  /* size of the ring buffer of the stream */
#define MOVIE_SLICE_WIDTH 16   /* the MDEC gives the picture in columns of this width */

/* ---- logo_movie.c ---- */

/* 0x38 bytes. Instance: gLogoMovieDecoder */
typedef struct {
    u_long *vlcBuffers[2];    /* 0x00 frames after DecDCTvlc */
    int vlcIndex;        /* 0x08 buffer that is being filled */
    u_short *imageBuffers[2]; /* 0x0C slices from the MDEC */
    int imageIndex;      /* 0x14 */
    RECT rects[2];       /* 0x18 place of the picture in each frame buffer */
    int rectIndex;       /* 0x28 */
    RECT slice;          /* 0x2C part that is being decoded */
    int isDone;          /* 0x34 picture complete */
} LogoMovieDecoder;

extern LogoMovieDecoder gLogoMovieDecoder;
extern u_long *gLogoMovieRingBuffer;
extern u_long *gLogoMovieVlcBuffer0, *gLogoMovieVlcBuffer1;
extern u_short *gLogoMovieImageBuffer0, *gLogoMovieImageBuffer1;
extern int gLogoMovieWidth, gLogoMovieHeight;
extern int gLogoMovieDone; /* last frame reached */

int LogoMoviePlay(void);
void LogoMovieInitDecoder(LogoMovieDecoder *decoder, short x0, short y0, short x1, short y1);
void LogoMovieInitStream(CdlLOC *cdPos, void (*callback)(void));
void LogoMovieStartRead(CdlLOC *cdPos);
u_long *LogoMovieReadFrame(LogoMovieDecoder *decoder);
void LogoMovieDecodeVlc(LogoMovieDecoder *decoder);
void LogoMovieDecodeCallback(void);
/* (LogoMovieDecoder *decoder); no parameters here because LogoMoviePlay passes a second argument: */
void LogoMovieWaitFrame();

/* ---- tv_movie.c ---- */

/* 0x48 bytes. Instance: gTvMovieDecoder */
typedef struct {
    u_long *vlcBuffers[2];    /* 0x00 frames after DecDCTvlc */
    int vlcIndex;             /* 0x08 buffer that is being filled */
    u_short *imageBuffers[2]; /* 0x0C slices from the MDEC */
    int imageIndex;           /* 0x14 */
    RECT rects[4];            /* 0x18 places of the last four pictures in VRAM */
    int rectIndex;            /* 0x38 */
    RECT slice;               /* 0x3C part that is being decoded */
    int isDone;               /* 0x44 picture complete */
} TvMovieDecoder;

extern TvMovieDecoder gTvMovieDecoder;
extern u_long *gTvMovieRingBuffer;
extern u_long *gTvMovieVlcBuffer0, *gTvMovieVlcBuffer1;
extern u_short *gTvMovieImageBuffer0, *gTvMovieImageBuffer1;
extern RECT gTvMovieSliceRect; /* slice to be uploaded */
extern int gTvMovieWidth, gTvMovieHeight;
extern int gTvMovieDone; /* last frame reached */

#define TV_X 0x200 /* place of the pictures in VRAM */
#define TV_Y 0x100
#define TV_WIDTH 16
#define TV_HEIGHT 64
#define TV_PICTURES 4 /* one below the other */

int TvMoviePlay(void);
void TvMovieInitDecoder(TvMovieDecoder *decoder, int x, int y, int step);
void TvMovieInitStream(CdlLOC *cdPos, void (*callback)(void));
void TvMovieStartRead(CdlLOC *cdPos);
u_long *TvMovieReadFrame(TvMovieDecoder *decoder);
void TvMovieDecodeVlc(TvMovieDecoder *decoder);
void TvMovieWaitFrame(TvMovieDecoder *decoder, int unused);
void TvMovieDecodeCallback(void);
void TvMovieEmptyStub(void);

/* ---- tv_movie_screen.c: name entry of the ranking beside the movie ---- */

void NameEntryRunWithMovie(void);
void NameEntryDrawWithMovie(void);
void TvMovieVSyncCallback(void);

extern SPRT gTvMovieSprites[];      /* [2] */
extern DR_MODE gTvMovieDrawModes[]; /* [2] */
extern short gTvMovieLastVSync;     /* VSync(1) when the screen was drawn last */

#endif /* GAME_MOVIE_H */
