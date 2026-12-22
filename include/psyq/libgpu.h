#ifndef PSYQ_LIBGPU_H
#define PSYQ_LIBGPU_H

/* libgpu: frame buffer, drawing environments and GPU packets ("primitives"). */

#include "psyq/types.h"

/* ---- Rectangles and environments ---- */

/* rectangle in the frame buffer, 8 bytes */
typedef struct {
    short x, y;
    short w, h;
} RECT;

/* packet with the drawing environment, 0x40 bytes; it stands in DRAWENV */
typedef struct {
    u_long tag;
    u_long code[15];
} DR_ENV;

/* drawing environment, 0x5C bytes */
typedef struct {
    RECT clip;       /* 0x00 drawing area */
    short ofs[2];    /* 0x08 added to all coordinates */
    RECT tw;         /* 0x0C texture window */
    u_short tpage;   /* 0x14 first texture page */
    u_char dtd;      /* 0x16 dither */
    u_char dfe;      /* 0x17 allow drawing into the displayed area */
    u_char isbg;     /* 0x18 fill the drawing area with r0, g0, b0 */
    u_char r0, g0, b0;
    DR_ENV dr_env;   /* 0x1C work area of the library */
} DRAWENV;

/* display environment, 0x14 bytes */
typedef struct {
    RECT disp;       /* 0x00 displayed part of the frame buffer */
    RECT screen;     /* 0x08 position on the screen; w, h 0: standard */
    u_char isinter;  /* 0x10 interlace */
    u_char isrgb24;  /* 0x11 24-bit mode */
    u_char pad0;     /* 0x12 PutDispEnv keeps the video mode here */
    u_char pad1;
} DISPENV;

/* ---- Packets ----
   Every packet starts with a tag: address of the next packet (low 24 bits)
   and number of words that follow (high 8 bits). `code` is the GPU command. */

/* view of the first two words of any packet */
typedef struct {
    unsigned addr : 24;
    unsigned len : 8;
    u_char r0, g0, b0, code;
} P_TAG;

/* triangle, textured, one color: 0x20 bytes */
typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    u_char u0, v0;
    u_short clut;
    short x1, y1;
    u_char u1, v1;
    u_short tpage;
    short x2, y2;
    u_char u2, v2;
    u_short pad1;
} POLY_FT3;

/* quadrangle, textured, one color: 0x28 bytes */
typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    u_char u0, v0;
    u_short clut;
    short x1, y1;
    u_char u1, v1;
    u_short tpage;
    short x2, y2;
    u_char u2, v2;
    u_short pad1;
    short x3, y3;
    u_char u3, v3;
    u_short pad2;
} POLY_FT4;

/* line, one color: 0x10 bytes */
typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    short x1, y1;
} LINE_F2;

/* sprite of any size: 0x14 bytes. The texture page is the one set last. */
typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    u_char u0, v0;
    u_short clut;
    short w, h;
} SPRT;

/* sprite of 16x16 (SPRT_16) or 8x8 (SPRT_8) pixels: 0x10 bytes */
typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    u_char u0, v0;
    u_short clut;
} SPRT_16;
typedef SPRT_16 SPRT_8;

/* filled rectangle: 0x10 bytes */
typedef struct {
    u_long tag;
    u_char r0, g0, b0, code;
    short x0, y0;
    short w, h;
} TILE;

/* drawing mode (texture page, dither, texture window), clipping area and
   drawing offset: 0xC bytes each */
typedef struct {
    u_long tag;
    u_long code[2];
} DR_MODE;
typedef DR_MODE DR_AREA;
typedef DR_MODE DR_OFFSET;

/* ---- Tags and ordering tables ---- */

#define setlen(p, _len) (((P_TAG *)(p))->len = (u_char)(_len))
#define getlen(p) ((u_char)((P_TAG *)(p))->len)
#define setcode(p, _code) (((P_TAG *)(p))->code = (u_char)(_code))
#define getcode(p) ((u_char)((P_TAG *)(p))->code)
#define setaddr(p, _addr) (((P_TAG *)(p))->addr = (u_long)(_addr))
#define getaddr(p) ((u_long)((P_TAG *)(p))->addr)

/* put packet p (or the chain p0..p1) behind the entry ot */
#define addPrim(ot, p) (setaddr(p, getaddr(ot)), setaddr(ot, p))
#define addPrims(ot, p0, p1) (setaddr(p1, getaddr(ot)), setaddr(ot, p0))

/* ---- Packet setup ---- */

/* bits of a drawing command */
#define setShadeTex(p, tge) \
    ((tge) ? setcode(p, getcode(p) | 0x01) : setcode(p, getcode(p) & ~0x01))
#define setSemiTrans(p, abe) \
    ((abe) ? setcode(p, getcode(p) | 0x02) : setcode(p, getcode(p) & ~0x02))

#define setPolyFT3(p) (setlen(p, 7), setcode(p, 0x24))
#define setPolyFT4(p) (setlen(p, 9), setcode(p, 0x2c))
#define setLineF2(p) (setlen(p, 3), setcode(p, 0x40))
#define setTile(p) (setlen(p, 3), setcode(p, 0x60))
#define setSprt(p) (setlen(p, 4), setcode(p, 0x64))
#define setSprt8(p) (setlen(p, 3), setcode(p, 0x74))
#define setSprt16(p) (setlen(p, 3), setcode(p, 0x7c))

#define setRGB0(p, _r0, _g0, _b0) ((p)->r0 = (_r0), (p)->g0 = (_g0), (p)->b0 = (_b0))
#define setXY0(p, _x0, _y0) ((p)->x0 = (_x0), (p)->y0 = (_y0))
#define setUV0(p, _u0, _v0) ((p)->u0 = (_u0), (p)->v0 = (_v0))
#define setWH(p, _w, _h) ((p)->w = (_w), (p)->h = (_h))
/* the four corners of a POLY_FT4 as an upright rectangle; its cel in the texture page */
#define setXYWH(p, x, y, w, h) \
    ((p)->x0 = (x), (p)->y0 = (y), (p)->x1 = (x) + (w), (p)->y1 = (y), \
     (p)->x2 = (x), (p)->y2 = (y) + (h), (p)->x3 = (x) + (w), (p)->y3 = (y) + (h))
#define setUVWH(p, u, v, w, h) \
    ((p)->u0 = (u), (p)->v0 = (v), (p)->u1 = (u) + (w), (p)->v1 = (v), \
     (p)->u2 = (u), (p)->v2 = (v) + (h), (p)->u3 = (u) + (w), (p)->v3 = (v) + (h))
#define setRECT(r, _x, _y, _w, _h) \
    ((r)->x = (_x), (r)->y = (_y), (r)->w = (_w), (r)->h = (_h))

/* names for textures: page (tp: 0 = 4 bits, 1 = 8 bits, 2 = 16 bits per pixel,
   abr: kind of transparency) and color table */
#define getTPage(tp, abr, x, y) \
    ((((tp) & 3) << 7) | (((abr) & 3) << 5) | (((y) & 0x100) >> 4) | (((x) & 0x3ff) >> 6) | (((y) & 0x200) << 2))
#define getClut(x, y) (((y) << 6) | (((x) >> 4) & 0x3f))

/* ---- Functions ---- */

/* system */
int ResetGraph(int mode);
int SetGraphDebug(int level);
int GetGraphDebug(void);
int SetGraphQueue(int mode);
void SetDispMask(int mask);
int DrawSync(int mode); /* 0: wait for the end, else: number of waiting requests */
void (*DrawSyncCallback(void (*func)()))();
int GetODE(void);

/* environments */
DRAWENV *SetDefDrawEnv(DRAWENV *env, int x, int y, int w, int h);
DISPENV *SetDefDispEnv(DISPENV *env, int x, int y, int w, int h);
DRAWENV *PutDrawEnv(DRAWENV *env);
DISPENV *PutDispEnv(DISPENV *env);
DRAWENV *GetDrawEnv(DRAWENV *env);
DISPENV *GetDispEnv(DISPENV *env);

/* frame buffer transfers; the functions ending in 2 bypass the queue */
int ClearImage(RECT *rect, u_char r, u_char g, u_char b);
int ClearImage2(RECT *rect, u_char r, u_char g, u_char b);
int LoadImage(RECT *rect, u_long *p);
int LoadImage2(RECT *rect, u_long *p);
int StoreImage(RECT *rect, u_long *p);
int StoreImage2(RECT *rect, u_long *p);
int MoveImage(RECT *rect, int x, int y);
int MoveImage2(RECT *rect, int x, int y);

/* ordering tables and drawing */
u_long *ClearOTag(u_long *ot, int n);
u_long *ClearOTagR(u_long *ot, int n);
int DrawPrim(u_long *p);
int DrawOTag(u_long *p);
int DrawOTag2(u_long *p);
void DrawOTagEnv(u_long *ot, DRAWENV *env);
void AddPrim(void *ot, void *p);
void AddPrims(void *ot, void *p0, void *p1);

/* packet setup */
void SetPolyFT3(void *p);
void SetPolyFT4(void *p);
void SetSprt(void *p);
void SetSprt16(void *p);
void SetTile(void *p);
void SetSemiTrans(void *p, int abe);
void SetShadeTex(void *p, int tge);
void SetDrawMode(DR_MODE *p, int dfe, int dtd, int tpage, RECT *tw);
void SetDrawArea(DR_AREA *p, RECT *r);
void SetDrawOffset(DR_OFFSET *p, u_short *ofs);
void SetDrawEnv(DR_ENV *dr_env, DRAWENV *env);
u_short GetTPage(int tp, int abr, int x, int y);
u_short GetClut(int x, int y);

#endif /* PSYQ_LIBGPU_H */
