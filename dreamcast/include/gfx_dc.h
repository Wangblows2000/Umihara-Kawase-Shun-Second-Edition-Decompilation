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

/* ---- Pictures in double resolution ----
   LoadImage finds those that are on the disc by itself. These functions are for pictures that the program puts together
   from parts: after the LoadImage of the normal picture they do the same with the parts in double resolution. Without
   such parts they do nothing. */

/* Copies the texels at fromX, fromY of the texture area to toX, toY. All x and w are in bytes; bits: 4 or 8 per
   texel. */
void GfxHdCopy(int toX, int toY, int fromX, int fromY, int w, int h, int bits);
/* Shows another picture at this place than LoadImage was called with: the one that the disc has for these data. x and w
   are in texels of 16 bits, as for LoadImage. Returns 0 if there is none. */
int GfxHdPicture(int x, int y, int w, int h, const void *data);
/* Draws a bitmap (1 bit per pixel) of w x h pixels in this color over a picture with 8 bits per texel that is already
   there in double resolution. The slanted edges get the finer steps. x is in bytes. */
void GfxHdBitmap(int x, int y, const unsigned char *bitmap, int w, int h, int color);

#endif /* GFX_DC_H */
