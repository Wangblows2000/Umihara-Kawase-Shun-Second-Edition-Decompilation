/* Renderer of the Dreamcast version (dreamcast/src/gfx.c), besides the functions
   of psyq/libgpu.h that it implements. */
#ifndef GFX_DC_H
#define GFX_DC_H

/* sets the video mode and starts the PVR; before the first call of any other function */
void GfxInit(void);

/* ---- Movies ----
   A movie decodes into a texture of MOVIE_TEXTURE_WIDTH x MOVIE_TEXTURE_HEIGHT
   texels, YUV422, not twiddled. There are two: one is shown while the other is filled. */
#define MOVIE_TEXTURE_WIDTH 512
#define MOVIE_TEXTURE_HEIGHT 256

/* The texture to fill next, an address in texture memory; NULL if there is no room. Waits until the PVR
   does not read it any more. */
void *GfxMovieTexture(int w, int h);
/* Shows the texture that was just filled at this place (coordinates of the game: 320x240, the output has 640x480), behind everything else, in this
   and all following frames until GfxMovieEnd. */
void GfxMovieShow(int x, int y, int w, int h);
/* Puts the picture shown last into an ordering table instead; valid for one frame like any packet. */
void GfxMovieShowInList(void *ot, int x, int y, int w, int h);
/* makes the texture just filled the one that GfxMovieShowInList draws */
void GfxMovieFlip(void);
void GfxMovieBackground(int r, int g, int b); /* color around the picture */
void GfxMovieEnd(void);

/* Draws one frame that contains nothing but the movie picture; for the time in which the game draws nothing. */
void GfxMovieDrawFrame(void);

#endif /* GFX_DC_H */
