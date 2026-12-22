/* libgpu sys.c: drawing queue, environments and access to the GPU. The functions with a
   leading _ are called through gpu_jtb. */

#include "lib.h"
#include "psyq/libgpu.h"
#include "psyq/libetc.h"
#include "psyq/memory.h"
#include "psyq/stdio.h"

/* functions that depend on the way the GPU is reached, 0x40 bytes */
typedef struct {
    char *rcsid;         /* 0x00 */
    int (*addque)();     /* 0x04 as addque2, without a copy of the data */
    int (*addque2)();    /* 0x08 add a request to the queue, or run it at once */
    int (*clr)();        /* 0x0C fill a rectangle */
    int (*ctl)();        /* 0x10 control command */
    int (*cwb)();        /* 0x14 send words */
    int (*cwc)();        /* 0x18 send a chain of packets by DMA */
    int (*drs)();        /* 0x1C read from the frame buffer */
    int (*dws)();        /* 0x20 write to the frame buffer */
    int (*exeque)();     /* 0x24 run waiting requests */
    int (*getctl)();     /* 0x28 last value of a control command */
    int (*otc)();        /* 0x2C clear an ordering table by DMA */
    int (*param)();      /* 0x30 ask the GPU for a setting */
    int (*reset)();      /* 0x34 */
    u_long (*status)();  /* 0x38 */
    int (*sync)();       /* 0x3C */
} GPU_IFACE;

/* waiting drawing request, 0x60 bytes */
typedef struct {
    int (*func)();   /* 0x0 called with param and arg */
    u_long *param;   /* 0x4 the data of the caller or data[] */
    int arg;         /* 0x8 */
    u_long data[21]; /* 0xC */
} GPU_QUEUE;

typedef void (*GPU_CB)();

/* state of the library, 0x80 bytes */
typedef struct {
    u_char version;        /* 0x00 GPU type, result of _version */
    u_char mode;           /* 0x01 SetGraphQueue; 0: no queue */
    u_char debug;          /* 0x02 SetGraphDebug */
    u_char reverse;        /* 0x03 mirrored picture */
    short w, h;            /* 0x04 size of the frame buffer */
    volatile int flag;     /* 0x08 1: there were requests since the last call of cb */
    void (*cb)();          /* 0x0C DrawSyncCallback */
    DRAWENV draw;          /* 0x10 current environments */
    volatile DISPENV disp; /* 0x6C */
} GPU_CTL;

extern GPU_CTL GEnv;
extern u_char gpu_iface[];
extern GPU_IFACE *gpu_jtb;
extern int (*GPU_printf)();
extern int gpu_vram_w[], gpu_vram_h[]; /* by GPU type */
extern u_char gpu_hdots[];             /* video clocks of a pixel, by width */
extern u_short gpu_hrange[];           /* start and end of a line, by video mode and width */

#define QUE_SIZE 64
#define QUE_MASK (QUE_SIZE - 1)
extern volatile GPU_QUEUE _que[QUE_SIZE];
extern volatile int _qin, _qout;
extern int _addque_mask, _exeque_mask, _reset_mask; /* saved interrupt masks */
extern int gpu_alarm_time, gpu_alarm_count;
extern u_char _ctlbuf[256]; /* last value of each control command */

extern u_long gpu_ot_term[]; /* packet behind every ordering table */
extern u_long gpu_ot_term_tag;
extern u_long gpu_move_param[];    /* two words before it are the tag and the command */
extern u_long gpu_clear_packet[];  /* built by _clr: the fill ... */
extern u_long gpu_clear_restore[]; /* ... and the drawing area as it was */

/* registers */
extern volatile u_long *GPU_DATA, *GPU_STATUS;
extern volatile u_long *D2_MADR, *D2_BCR, *D2_CHCR; /* DMA: packets */
extern volatile u_long *D6_MADR, *D6_BCR, *D6_CHCR; /* DMA: clear table */
extern volatile u_long *gpu_DPCR;

#define GPU_READY 0x04000000      /* GPU_STATUS: takes a command */
#define GPU_READY_READ 0x08000000 /* has data of the frame buffer */

/* control commands, written to GPU_STATUS; the parameter is in the low bits */
#define GP1_RESET 0x00000000
#define GP1_RESET_BUFFER 0x01000000
#define GP1_ACK_INTR 0x02000000
#define GP1_DISPLAY 0x03000000 /* 0 on, 1 off */
#define GP1_DMA 0x04000000     /* direction: 0 off, 2 to the GPU, 3 from the GPU */
#define GP1_DISP_START 0x05000000
#define GP1_DISP_X 0x06000000  /* range on the screen */
#define GP1_DISP_Y 0x07000000
#define GP1_DISP_MODE 0x08000000
#define GP1_VRAM_SIZE 0x09000000
#define GP1_ASK 0x10000000     /* see _param */

/* drawing commands, for GPU_DATA and packets */
#define GP0_CLEAR_CACHE 0x01000000
#define GP0_FILL 0x02000000    /* fast fill, ignores the environment */
#define GP0_TILE 0x60000000    /* rectangle as in TILE */
#define GP0_WRITE 0xA0000000   /* RAM to frame buffer */
#define GP0_READ 0xC0000000    /* frame buffer to RAM */
#define GP0_MODE 0xE1000000    /* drawing mode: | 0x200 dither, | 0x400 draw into the displayed area */
#define GP0_TEX_WINDOW 0xE2000000
#define GP0_AREA_START 0xE3000000
#define GP0_AREA_END 0xE4000000
#define GP0_OFFSET 0xE5000000
#define GP0_MASK_BIT 0xE6000000

/* a value for *D2_CHCR: channel off, set for a chain of packets */
#define DMA_CHAIN 0x401

#define CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : (v) > (hi) ? (hi) : (v))

void checkRECT(char *s, RECT *r);
int _exeque();
int _version(int mode);
void _image2_callback(void);
void _memset(u_char *p, int c, int n);

/* gpu_iface.rcsid points to it */
const char GPU_rcsid[] = "$Id: sys.c,v 1.140 1998/01/12 07:52:27 noda Exp yos $";

/* mode 0: reset all, 1: only stop drawing, 3: keep the display settings, 5: as 0
   without message; + 8: larger video memory. Returns the
   GPU type for mode 0, else 0. */
int ResetGraph(int mode)
{
    switch (mode & 7) {
    case 0:
    case 3:
        printf("ResetGraph:jtb=%08x,env=%08x\n", gpu_iface, &GEnv);
    case 5:
        _memset(&GEnv, 0, sizeof(GEnv));
        ResetCallback();
        GPU_cw((u_long)gpu_jtb & 0xFFFFFF);
        GEnv.version = _reset(mode);
        GEnv.mode = 1;
        GEnv.w = gpu_vram_w[GEnv.version];
        GEnv.h = gpu_vram_h[GEnv.version];
        _memset(&GEnv.draw, -1, sizeof(GEnv.draw));
        _memset(&GEnv.disp, -1, sizeof(GEnv.disp));
        return GEnv.version;
    }
    if (GEnv.debug >= 2)
        GPU_printf("ResetGraph(%d)...\n", mode);
    return gpu_jtb->reset(1);
}

/* level 1: check rectangles, 2: print all calls; returns the old level */
int SetGraphDebug(int level)
{
    int old = GEnv.debug;

    GEnv.debug = level;
    if (GEnv.debug)
        GPU_printf("SetGraphDebug:level:%d,type:%d reverse:%d\n", GEnv.debug, GEnv.version, GEnv.reverse);
    return old;
}

/* mode 0: requests run at once and the caller waits; returns the old mode */
int SetGraphQueue(int mode)
{
    int old = GEnv.mode;

    if (GEnv.debug >= 2)
        GPU_printf("SetGrapQue(%d)...\n", mode);
    if (mode != GEnv.mode) {
        gpu_jtb->reset(1);
        GEnv.mode = mode;
        DMACallback(DMA_GPU, 0);
    }
    return old;
}

int GetGraphDebug(void)
{
    return GEnv.debug;
}

/* func is called when the queue has become empty; returns the old function */
GPU_CB DrawSyncCallback(GPU_CB func)
{
    GPU_CB old;

    if (GEnv.debug >= 2)
        GPU_printf("DrawSyncCallback(%08x)...\n", func);
    old = GEnv.cb;
    GEnv.cb = func;
    return old;
}

/* 0: picture off */
void SetDispMask(int mask)
{
    if (GEnv.debug >= 2)
        GPU_printf("SetDispMask(%d)...\n", mask);
    if (mask == 0)
        _memset(&GEnv.disp, -1, sizeof(GEnv.disp));
    gpu_jtb->ctl(mask ? GP1_DISPLAY : GP1_DISPLAY | 1);
}

/* mode 0: waits until all is drawn, returns 0 or -1 after a timeout. Else: returns the
   number of waiting requests, 1 also if only the last one still runs */
int DrawSync(int mode)
{
    if (GEnv.debug >= 2) {
        GPU_printf("DrawSync(%d)...\n", mode);
    }
    return gpu_jtb->sync(mode);
}

/* debug output for the frame buffer functions: level 1 reports bad rectangles,
   2 all of them; s: name of the caller */
void checkRECT(char *s, RECT *r)
{
    switch (GEnv.debug) {
    case 1:
        if (r->w > GEnv.w || r->w + r->x > GEnv.w || r->y > GEnv.h || r->y + r->h > GEnv.h
            || r->w <= 0 || r->x < 0 || r->y < 0 || r->h <= 0) {
            GPU_printf("%s:bad RECT", s);
            GPU_printf("(%d,%d)-(%d,%d)\n", r->x, r->y, r->w, r->h);
        }
        break;
    case 2:
        GPU_printf("%s:", s);
        GPU_printf("(%d,%d)-(%d,%d)\n", r->x, r->y, r->w, r->h);
        break;
    }
}

/* Requests for the queue. Results: their number in it, 0 if done at once, -1
   after a timeout. */
int ClearImage(RECT *rect, u_char r, u_char g, u_char b)
{
    checkRECT("ClearImage", rect);
    return gpu_jtb->addque2(gpu_jtb->clr, rect, sizeof(RECT), (b << 16) | (g << 8) | r);
}

/* the same, also when the area is displayed (bit 31: draw into it) */
int ClearImage2(RECT *rect, u_char r, u_char g, u_char b)
{
    checkRECT("ClearImage2", rect);
    return gpu_jtb->addque2(gpu_jtb->clr, rect, sizeof(RECT), 0x80000000 | (b << 16) | (g << 8) | r);
}

int LoadImage(RECT *rect, u_long *p)
{
    checkRECT("LoadImage", rect);
    return gpu_jtb->addque2(gpu_jtb->dws, rect, sizeof(RECT), p);
}

int StoreImage(RECT *rect, u_long *p)
{
    checkRECT("StoreImage", rect);
    return gpu_jtb->addque2(gpu_jtb->drs, rect, sizeof(RECT), p);
}

int MoveImage(RECT *rect, int x, int y)
{
    checkRECT("MoveImage", rect);
    if (rect->w == 0 || rect->h == 0)
        return -1;
    gpu_move_param[0] = *(u_long *)&rect->x;
    gpu_move_param[1] = (y << 16) | (x & 0xFFFF);
    gpu_move_param[2] = *(u_long *)&rect->w;
    return gpu_jtb->addque2(gpu_jtb->cwc, gpu_move_param - 2, 20, 0);
}

/* Links the n entries of an ordering table forwards, the last one to the packet
   gpu_ot_term; returns that entry */
u_long *ClearOTag(u_long *ot, int n)
{
    u_long *t;

    if (GEnv.debug >= 2) {
        GPU_printf("ClearOTag(%08x,%d)...\n", ot, n);
    }
    while (--n) {
        setlen(ot, 0);
        setaddr(ot, ot + 1);
        ot++;
    }
    t = &gpu_ot_term_tag;
    *t = ((u_long)gpu_ot_term & 0xFFFFFF) | 0x04000000;
    *ot = (u_long)t & 0xFFFFFF;
    return ot;
}

/* The same backwards, by DMA: ot[n - 1] is drawn first, ot[0] last */
u_long *ClearOTagR(u_long *ot, int n)
{
    u_long *t;

    if (GEnv.debug >= 2) {
        GPU_printf("ClearOTagR(%08x,%d)...\n", ot, n);
    }
    gpu_jtb->otc(ot, n);
    t = &gpu_ot_term_tag;
    *t = ((u_long)gpu_ot_term & 0xFFFFFF) | 0x04000000;
    *ot = (u_long)t & 0xFFFFFF;
    return ot;
}

/* draws one packet, waits before it */
int DrawPrim(u_long *p)
{
    int len = getlen(p);

    gpu_jtb->sync(0);
    return gpu_jtb->cwb(p + 1, len);
}

int DrawOTag(u_long *p)
{
    if (GEnv.debug >= 2) {
        GPU_printf("DrawOTag(%08x)...\n", p);
    }
    return gpu_jtb->addque2(gpu_jtb->cwc, p, 0, 0);
}

/* sets the drawing environment; its packet is made in env->dr_env */
DRAWENV *PutDrawEnv(DRAWENV *env)
{
    if (GEnv.debug >= 2)
        GPU_printf("PutDrawEnv(%08x)...\n", env);
    SetDrawEnv(&env->dr_env, env);
    env->dr_env.tag |= 0xFFFFFF;
    gpu_jtb->addque2(gpu_jtb->cwc, &env->dr_env, sizeof(DR_ENV), 0);
    memcpy(&GEnv.draw, env, sizeof(DRAWENV));
    return env;
}

/* sets the drawing environment and draws the ordering table */
void DrawOTagEnv(u_long *ot, DRAWENV *env)
{
    if (GEnv.debug >= 2)
        GPU_printf("DrawOTagEnv(%08x,&08x)...\n", ot, env);
    SetDrawEnv(&env->dr_env, env);
    env->dr_env.tag = (env->dr_env.tag & 0xFF000000) | ((u_long)ot & 0xFFFFFF);
    gpu_jtb->addque2(gpu_jtb->cwc, &env->dr_env, sizeof(DR_ENV), 0);
    memcpy(&GEnv.draw, env, sizeof(DRAWENV));
}

DRAWENV *GetDrawEnv(DRAWENV *env)
{
    memcpy(env, &GEnv.draw, sizeof(DRAWENV));
    return env;
}

/* Sets the display environment: start of the picture, video mode and range on the
   screen, the last two only if they change. env->pad0 becomes the video mode;
   8 in it forces the range after a new mode. */
DISPENV *PutDispEnv(DISPENV *env)
{
    int hs, he, vs, ve;    /* start and end on the screen: video clocks, lines */
    int mode = GP1_DISP_MODE;
    int k;                 /* class of the picture width */
    int d;
    int fits;
    volatile RECT *r;

    if (GEnv.debug >= 2)
        GPU_printf("PutDispEnv(%08x)...\n", env);
    gpu_jtb->ctl(GP1_DISP_START | ((env->disp.y & 0x3FF) << 10) | (env->disp.x & 0x3FF));
    r = &GEnv.disp.disp;
    if (*(long *)&GEnv.disp.isinter != *(long *)&env->isinter
        || r->x != env->disp.x || r->y != env->disp.y
        || r->w != env->disp.w || r->h != env->disp.h) {
        env->pad0 = GetVideoMode();
        if (env->pad0 == MODE_PAL)
            mode |= 8;
        if (env->isrgb24)
            mode |= 0x10;
        if (env->isinter)
            mode |= 0x20;
        if (GEnv.reverse)
            mode |= 0x80;
        if (env->disp.w > 280) {
            if (env->disp.w <= 352)
                mode |= 1;
            else if (env->disp.w <= 400)
                mode |= 0x40;
            else if (env->disp.w <= 560)
                mode |= 2;
            else
                mode |= 3;
        }
        fits = env->disp.h <= (env->pad0 ? 288 : 256);
        if (!fits)
            mode |= 0x24;
        gpu_jtb->ctl(mode);
        env->pad0 = 8;
    }
    r = &GEnv.disp.screen;
    if (r->x != env->screen.x || r->y != env->screen.y
        || r->w != env->screen.w || r->h != env->screen.h
        || env->pad0 == 8) {
        env->pad0 = GetVideoMode();
        vs = env->screen.y + (env->pad0 ? 0x13 : 0x10);
        ve = vs + (env->screen.h ? env->screen.h : 0xF0);
        if (env->disp.w <= 280)
            k = 0;
        else if (env->disp.w <= 352)
            k = 1;
        else if (env->disp.w <= 400)
            k = 2;
        else if (env->disp.w <= 560)
            k = 3;
        else
            k = 4;
        hs = gpu_hrange[(env->pad0 * 5 + k) * 2] + env->screen.x * gpu_hdots[k];
        d = gpu_hrange[(env->pad0 * 5 + k) * 2 + 1] - gpu_hrange[(env->pad0 * 5 + k) * 2];
        he = hs + (env->screen.w ? (d * env->screen.w) >> 8 : d);
        if (env->pad0) {
            hs = CLAMP(hs, 0x21C, 0xC94);
            he = CLAMP(he, hs + gpu_hdots[k] * 4, 0xCBC);
            vs = CLAMP(vs, 0x13, 0x12F);
            ve = CLAMP(ve, vs + 2, 0x131);
        } else {
            hs = CLAMP(hs, 0x1F4, 0xCB2);
            he = CLAMP(he, hs + gpu_hdots[k] * 4, 0xCDA);
            vs = CLAMP(vs, 0x10, 0x101);
            ve = CLAMP(ve, vs + 2, 0x102);
        }
        gpu_jtb->ctl(GP1_DISP_X | ((he & 0xFFF) << 12) | (hs & 0xFFF));
        gpu_jtb->ctl(GP1_DISP_Y | ((ve & 0x3FF) << 10) | (vs & 0x3FF));
    }
    memcpy(&GEnv.disp, env, sizeof(DISPENV));
    return env;
}

DISPENV *GetDispEnv(DISPENV *env)
{
    memcpy(env, &GEnv.disp, sizeof(DISPENV));
    return env;
}

/* 1: odd field */
int GetODE(void)
{
    return gpu_jtb->status() >> 31;
}

void SetDrawArea(DR_AREA *p, RECT *r)
{
    setlen(p, 2);
    p->code[0] = get_cs(r->x, r->y);
    p->code[1] = get_ce((short)(r->x + r->w - 1), (short)(r->y + r->h - 1));
}

void SetDrawOffset(DR_OFFSET *p, u_short *ofs)
{
    setlen(p, 2);
    p->code[0] = get_ofs((short)ofs[0], (short)ofs[1]);
    p->code[1] = 0;
}

/* Makes the packet of a drawing environment: 6 commands, and the rectangle for
   isbg. This version always fills with a normal rectangle. */
void SetDrawEnv2(DR_ENV *dr, DRAWENV *env)
{
    u_long *p = (u_long *)dr;
    RECT r;
    int len;

    p[1] = get_cs(env->clip.x, env->clip.y);
    p[2] = get_ce((short)(env->clip.w + env->clip.x - 1), (short)(env->clip.y + env->clip.h - 1));
    p[3] = get_ofs(env->ofs[0], env->ofs[1]);
    p[4] = get_mode(env->dfe, env->dtd, env->tpage);
    p[5] = get_tw(&env->tw);
    p[6] = GP0_MASK_BIT;
    len = 7;
    if (env->isbg) {
        r.x = env->clip.x;
        r.y = env->clip.y;
        r.w = env->clip.w;
        r.h = env->clip.h;
        r.w = CLAMP(r.w, 0, GEnv.w - 1);
        r.h = CLAMP(r.h, 0, GEnv.h - 1);
        r.x -= env->ofs[0];
        r.y -= env->ofs[1];
        p[len++] = GP0_TILE | (env->b0 << 16) | (env->g0 << 8) | env->r0;
        p[len++] = *(u_long *)&r.x;
        p[len++] = *(u_long *)&r.w;
    }
    setlen(p, len - 1);
}

/* The same; an area that is aligned to 64 pixels is filled with the faster fill
   command, which ignores the offset */
void SetDrawEnv(DR_ENV *dr, DRAWENV *env)
{
    u_long *p = (u_long *)dr;
    RECT r;
    int len;

    p[1] = get_cs(env->clip.x, env->clip.y);
    p[2] = get_ce((short)(env->clip.w + env->clip.x - 1), (short)(env->clip.y + env->clip.h - 1));
    p[3] = get_ofs(env->ofs[0], env->ofs[1]);
    p[4] = get_mode(env->dfe, env->dtd, env->tpage);
    p[5] = get_tw(&env->tw);
    p[6] = GP0_MASK_BIT;
    len = 7;
    if (env->isbg) {
        r.x = env->clip.x;
        r.y = env->clip.y;
        r.w = env->clip.w;
        r.h = env->clip.h;
        r.w = CLAMP(r.w, 0, GEnv.w - 1);
        r.h = CLAMP(r.h, 0, GEnv.h - 1);
        if ((r.x & 0x3F) || (r.w & 0x3F)) {
            r.x -= env->ofs[0];
            r.y -= env->ofs[1];
            p[len++] = GP0_TILE | (env->b0 << 16) | (env->g0 << 8) | env->r0;
            p[len++] = *(u_long *)&r.x;
            p[len++] = *(u_long *)&r.w;
        } else {
            p[len++] = GP0_FILL | (env->b0 << 16) | (env->g0 << 8) | env->r0;
            p[len++] = *(u_long *)&r.x;
            p[len++] = *(u_long *)&r.w;
        }
    }
    setlen(p, len - 1);
}

/* drawing mode; dfe: draw into the displayed area, dtd: dither */
u_long get_mode(int dfe, int dtd, int tpage)
{
    return ((dtd) ? GP0_MODE | 0x200 : GP0_MODE) | ((dfe) ? 0x400 : 0) | (tpage & 0x9FF);
}

/* GPU commands of the drawing environment: upper left corner of the area */
u_long get_cs(short x, short y)
{
    short cy;

    x = CLAMP(x, 0, GEnv.w - 1);
    cy = CLAMP(y, 0, GEnv.h - 1);
    return GP0_AREA_START | ((cy & 0x3FF) << 10) | (x & 0x3FF);
}

/* lower right corner of the area */
u_long get_ce(short x, short y)
{
    short cy;

    x = CLAMP(x, 0, GEnv.w - 1);
    cy = CLAMP(y, 0, GEnv.h - 1);
    return GP0_AREA_END | ((cy & 0x3FF) << 10) | (x & 0x3FF);
}

/* drawing offset */
u_long get_ofs(int x, int y)
{
    return GP0_OFFSET | ((y & 0x7FF) << 11) | (x & 0x7FF);
}

/* texture window, in units of 8 pixels */
u_long get_tw(RECT *tw)
{
    u_long pat[4];

    if (tw) {
        pat[0] = (tw->x & 0xFF) >> 3;
        pat[2] = (-tw->w & 0xFF) >> 3;
        pat[1] = (tw->y & 0xFF) >> 3;
        pat[3] = (-tw->h & 0xFF) >> 3;
        return GP0_TEX_WINDOW | (pat[1] << 15) | (pat[0] << 10) | (pat[3] << 5) | pat[2];
    }
    return 0;
}

u_long _status(void)
{
    return *GPU_STATUS;
}

/* clears an ordering table by DMA; n, or -1 after a timeout */
int _otc(u_long *ot, int n)
{
    *gpu_DPCR |= 0x08000000;
    *D6_CHCR = 0;
    *D6_MADR = (u_long)&ot[n - 1];
    *D6_BCR = n;
    *D6_CHCR = 0x11000002;
    set_alarm();
    while (*D6_CHCR & DMA_BUSY) {
        if (get_alarm()) {
            return -1;
        }
    }
    return n;
}

/* fills a rectangle; color bit 31: also in the displayed area. If it is not aligned to 64 pixels,
   a normal rectangle is drawn, with the area opened before and restored after it. */
int _clr(RECT *rect, u_long color)
{
    rect->w = CLAMP(rect->w, 0, GEnv.w - 1);
    rect->h = CLAMP(rect->h, 0, GEnv.h - 1);
    if ((rect->x & 0x3F) || (rect->w & 0x3F)) {
        gpu_clear_packet[0] = ((u_long)gpu_clear_restore & 0xFFFFFF) | 0x08000000;
        gpu_clear_packet[1] = GP0_AREA_START;
        gpu_clear_packet[2] = GP0_AREA_END | 0xFFFFFF;
        gpu_clear_packet[3] = GP0_OFFSET;
        gpu_clear_packet[4] = GP0_MASK_BIT;
        gpu_clear_packet[5] = (*GPU_STATUS & 0x7FF) | GP0_MODE | ((color >> 31) << 10);
        gpu_clear_packet[6] = (color & 0xFFFFFF) | GP0_TILE;
        gpu_clear_packet[7] = *(u_long *)&rect->x;
        gpu_clear_packet[8] = *(u_long *)&rect->w;
        gpu_clear_restore[0] = 0x3FFFFFF;
        gpu_clear_restore[1] = _param(3) | GP0_AREA_START;
        gpu_clear_restore[2] = _param(4) | GP0_AREA_END;
        gpu_clear_restore[3] = _param(5) | GP0_OFFSET;
    } else {
        gpu_clear_packet[0] = 0x5FFFFFF;
        gpu_clear_packet[1] = GP0_MASK_BIT;
        gpu_clear_packet[2] = (*GPU_STATUS & 0x7FF) | GP0_MODE | ((color >> 31) << 10);
        gpu_clear_packet[3] = (color & 0xFFFFFF) | GP0_FILL;
        gpu_clear_packet[4] = *(u_long *)&rect->x;
        gpu_clear_packet[5] = *(u_long *)&rect->w;
    }
    _cwc(gpu_clear_packet);
    return 0;
}

/* writes p to the frame buffer: the first words by CPU, blocks of 16 by DMA */
int _dws(RECT *rect, u_long *p)
{
    int size;
    int n;
    int nblk;
    int mode = 0;

    set_alarm();
    rect->w = CLAMP(rect->w, 0, GEnv.w);
    rect->h = CLAMP(rect->h, 0, GEnv.h);
    size = (rect->w * rect->h + 1) / 2;
    if (size <= 0)
        return -1;
    n = size % 16;
    nblk = size / 16;
    while (!(*GPU_STATUS & GPU_READY)) {
        if (get_alarm())
            return -1;
    }
    *GPU_STATUS = GP1_DMA;
    *GPU_DATA = GP0_CLEAR_CACHE;
    /* mode is always 0 */
    *GPU_DATA = mode ? 0xB0000000 : GP0_WRITE;
    *GPU_DATA = *(u_long *)&rect->x;
    *GPU_DATA = *(u_long *)&rect->w;
    for (n--; n != -1; n--)
        *GPU_DATA = *p++;
    if (nblk) {
        *GPU_STATUS = GP1_DMA | 2;
        *D2_MADR = (u_long)p;
        *D2_BCR = (nblk << 16) | 0x10;
        *D2_CHCR = DMA_BUSY | 0x201;
    }
    return 0;
}

/* reads from the frame buffer in the same way */
int _drs(RECT *rect, u_long *p)
{
    int size;
    int n;
    int nblk;

    set_alarm();
    rect->w = CLAMP(rect->w, 0, GEnv.w);
    rect->h = CLAMP(rect->h, 0, GEnv.h);
    size = (rect->w * rect->h + 1) / 2;
    if (size <= 0)
        return -1;
    n = size % 16;
    nblk = size / 16;
    while (!(*GPU_STATUS & GPU_READY)) {
        if (get_alarm())
            return -1;
    }
    *GPU_STATUS = GP1_DMA;
    *GPU_DATA = GP0_CLEAR_CACHE;
    *GPU_DATA = GP0_READ;
    *GPU_DATA = *(u_long *)&rect->x;
    *GPU_DATA = *(u_long *)&rect->w;
    while (!(*GPU_STATUS & GPU_READY_READ)) {
        if (get_alarm())
            return -1;
    }
    for (n--; n != -1; n--)
        *p++ = *GPU_DATA;
    if (nblk) {
        *GPU_STATUS = GP1_DMA | 3;
        *D2_MADR = (u_long)p;
        *D2_BCR = (nblk << 16) | 0x10;
        *D2_CHCR = DMA_BUSY | 0x200;
    }
    return 0;
}

void _ctl(u_long v)
{
    *GPU_STATUS = v;
    _ctlbuf[v >> 24] = v;
}

int _getctl(int n)
{
    return _ctlbuf[n];
}

int _cwb(u_long *p, int n)
{
    int i = n - 1;

    *GPU_STATUS = GP1_DMA;
    if (n != 0) {
        do {
            *GPU_DATA = *p++;
        } while (--i != -1);
    }
    return 0;
}

void _cwc(u_long addr)
{
    *GPU_STATUS = GP1_DMA | 2;
    *D2_MADR = addr;
    *D2_BCR = 0;
    *D2_CHCR = DMA_BUSY | DMA_CHAIN;
}

/* n: 3, 4 corners of the drawing area, 5 offset, 7 GPU version */
u_long _param(u_long n)
{
    *GPU_STATUS = n | GP1_ASK;
    return *GPU_DATA & 0xFFFFFF;
}

/* _addque2 for param that is not copied */
int _addque(int (*func)(), u_long *param, int arg)
{
    return _addque2(func, param, 0, arg);
}

/* Runs func(param, arg) at once if nothing waits, else puts it into the queue. len
   bytes of param are copied, with len 0 the data must stay as it is. Returns
   the number of waiting requests, -1 after a timeout. */
int _addque2(int (*func)(), u_long *param, int len, int arg)
{
    int i;

    set_alarm();
    while (((_qin + 1) & QUE_MASK) == _qout) {
        if (get_alarm())
            return -1;
        _exeque();
    }
    _addque_mask = SetIntrMask(0);
    GEnv.flag = 1;
    if (GEnv.mode == 0 || (_qin == _qout && !(*D2_CHCR & DMA_BUSY) && GEnv.cb == 0)) {
        while (!(*GPU_STATUS & GPU_READY))
            ;
        func(param, arg);
        SetIntrMask(_addque_mask);
        return 0;
    }
    DMACallback(DMA_GPU, _exeque);
    if (len) {
        for (i = 0; i < len / 4; i++)
            _que[_qin].data[i] = param[i];
        _que[_qin].param = _que[_qin].data;
    } else {
        _que[_qin].param = param;
    }
    _que[_qin].arg = arg;
    _que[_qin].func = func;
    _qin = (_qin + 1) & QUE_MASK;
    SetIntrMask(_addque_mask);
    _exeque();
    return (_qin - _qout) & QUE_MASK;
}

/* Runs requests until one starts a DMA; also the interrupt handler for its end.
   Calls GEnv.cb when all are done. Returns the number of waiting requests, 1
   if a DMA still runs. */
int _exeque(void)
{
    GPU_CB cb;

    if (*D2_CHCR & DMA_BUSY)
        return 1;
    _exeque_mask = SetIntrMask(0);
    if (_qin != _qout && !(*D2_CHCR & DMA_BUSY)) {
        do {
            if (((_qout + 1) & QUE_MASK) == _qin && GEnv.cb == 0)
                DMACallback(DMA_GPU, 0);
            while (!(*GPU_STATUS & GPU_READY))
                ;
            _que[_qout].func(_que[_qout].param, _que[_qout].arg);
            _qout = (_qout + 1) & QUE_MASK;
        } while (_qin != _qout && !(*D2_CHCR & DMA_BUSY));
    }
    SetIntrMask(_exeque_mask);
    if (_qin == _qout && !(*D2_CHCR & DMA_BUSY)) {
        if (GEnv.flag && (cb = GEnv.cb)) {
            GEnv.flag = 0;
            cb();
        }
    }
    return (_qin - _qout) & QUE_MASK;
}

/* Empties the queue and resets the GPU (mode & 7 = 0, 5) or only its command
   buffer (1, 3). Returns the GPU type for mode & 7 = 0, else 0. */
int _reset(int mode)
{
    _reset_mask = SetIntrMask(0);
    _qin = _qout = 0;
    switch (mode & 7) {
    case 0:
    case 5:
        *D2_CHCR = DMA_CHAIN;
        *gpu_DPCR |= 0x800;
        *GPU_STATUS = GP1_RESET;
        _memset(_ctlbuf, 0, sizeof(_ctlbuf));
        _memset((u_char *)_que, 0, sizeof(_que));
        break;
    case 1:
    case 3:
        *D2_CHCR = DMA_CHAIN;
        *gpu_DPCR |= 0x800;
        *GPU_STATUS = GP1_ACK_INTR;
        *GPU_STATUS = GP1_RESET_BUFFER;
        break;
    }
    SetIntrMask(_reset_mask);
    if (mode & 7)
        return 0;
    return _version(mode);
}

/* see DrawSync */
int _sync(int mode)
{
    int n;

    if (mode == 0) {
        set_alarm();
        while (_qin != _qout) {
            _exeque();
            if (get_alarm())
                return -1;
        }
        while ((*D2_CHCR & DMA_BUSY) || !(*GPU_STATUS & GPU_READY)) {
            if (get_alarm())
                return -1;
        }
        return 0;
    }
    n = (_qin - _qout) & QUE_MASK;
    if (n)
        _exeque();
    return (((*D2_CHCR & DMA_BUSY) || !(*GPU_STATUS & GPU_READY)) && n == 0) ? 1 : n;
}

/* starts the time limit of a wait loop: 4 seconds */
inline void set_alarm(void)
{
    gpu_alarm_time = VSync(-1) + 240;
    gpu_alarm_count = 0;
}

/* If the time is over: message, reset as _reset(1), and -1. Else 0. */
int get_alarm(void)
{
    if (gpu_alarm_time < VSync(-1) || gpu_alarm_count++ > 0xF0000) {
        *GPU_STATUS;
        printf("GPU timeout:que=%d,stat=%08x,chcr=%08x,madr=%08x\n", (_qin - _qout) & QUE_MASK, *GPU_STATUS,
               *D2_CHCR, *D2_MADR);
        _reset_mask = SetIntrMask(0);
        _qin = _qout = 0;
        *D2_CHCR = DMA_CHAIN;
        *gpu_DPCR |= 0x800;
        *GPU_STATUS = GP1_ACK_INTR;
        *GPU_STATUS = GP1_RESET_BUFFER;
        SetIntrMask(_reset_mask);
        return -1;
    }
    return 0;
}

/* GPU type: 0 old, 1 new, 2 new with the larger memory (mode & 8) */
int _version(int mode)
{
    *GPU_STATUS = GP1_ASK | 7;
    if ((*GPU_DATA & 0xFFFFFF) != 2) {
        *GPU_DATA = (*GPU_STATUS & 0x3FFF) | GP0_MODE | 0x1000;
        *GPU_DATA;
        return 0;
    }
    if (!(mode & 8)) {
        return 1;
    }
    *GPU_STATUS = GP1_VRAM_SIZE | 1;
    return 2;
}

/* The functions ending in 2 do not use the queue: they wait until the GPU is free
   and start at once. The rest of the queue goes on after them. */
int LoadImage2(RECT *rect, u_long *p)
{
    checkRECT("LoadImage2", rect);
    set_alarm();
    while ((*D2_CHCR & DMA_BUSY) || !(*GPU_STATUS & GPU_READY)) {
        if (get_alarm()) {
            return -1;
        }
    }
    DMACallback(DMA_GPU, _image2_callback);
    gpu_jtb->dws(rect, p);
    return 0;
}

int StoreImage2(RECT *rect, u_long *p)
{
    checkRECT("StoreImage", rect);
    set_alarm();
    while ((*D2_CHCR & DMA_BUSY) || !(*GPU_STATUS & GPU_READY)) {
        if (get_alarm()) {
            return -1;
        }
    }
    DMACallback(DMA_GPU, _image2_callback);
    gpu_jtb->drs(rect, p);
    return 0;
}

int MoveImage2(RECT *rect, int x, int y)
{
    checkRECT("MoveImage", rect);
    set_alarm();
    while ((*D2_CHCR & DMA_BUSY) || !(*GPU_STATUS & GPU_READY)) {
        if (get_alarm()) {
            return -1;
        }
    }
    DMACallback(DMA_GPU, _image2_callback);
    if (rect->w == 0 || rect->h == 0)
        return -1;
    gpu_move_param[0] = *(u_long *)&rect->x;
    gpu_move_param[1] = (y << 16) | (x & 0xFFFF);
    gpu_move_param[2] = *(u_long *)&rect->w;
    gpu_jtb->cwc(gpu_move_param - 2);
    return 0;
}

int DrawOTag2(u_long *p)
{
    if (GEnv.debug >= 2) {
        GPU_printf("DrawOTag(%08x)...\n", p);
    }
    set_alarm();
    while ((*D2_CHCR & DMA_BUSY) || !(*GPU_STATUS & GPU_READY)) {
        if (get_alarm()) {
            return -1;
        }
    }
    DMACallback(DMA_GPU, _image2_callback);
    gpu_jtb->cwc(p);
    return 0;
}

/* end of a transfer without queue: goes on with the queue */
void _image2_callback(void)
{
    DMACallback(DMA_GPU, _exeque);
}

void _memset(u_char *p, int c, int n)
{
    int i = n - 1;

    if (n != 0) {
        do {
            *p++ = c;
        } while (--i != -1);
    }
}
