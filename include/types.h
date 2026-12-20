#ifndef TYPES_H
#define TYPES_H

/* PsyQ libgpu / libetc structures (layout per PsyQ 4.x headers) */
typedef struct {
    short x, y;
    short w, h;
} RECT;

typedef struct {
    RECT disp;
    RECT screen;
    unsigned char isinter;
    unsigned char isrgb24;
    unsigned char pad0, pad1;
} DISPENV; /* 0x14 */

typedef struct {
    unsigned int tag;
    unsigned int code[15];
} DR_ENV;

typedef struct {
    RECT clip;
    short ofs[2];
    RECT tw;
    unsigned short tpage;
    unsigned char dtd;
    unsigned char dfe;
    unsigned char isbg;
    unsigned char r0, g0, b0;
    DR_ENV dr_env;
} DRAWENV; /* 0x5C */

/* Game-side ordering-table buffer, 0x140 bytes (80 entries) */
typedef struct {
    unsigned int ot[80];
} OTBUF;

#endif /* TYPES_H */
