#include "lib.h"
#include "psyq/libgpu.h"
#include "psyq/libetc.h"
#include "psyq/libapi.h"
#include "psyq/memory.h"
#include "psyq/stdio.h"

/* libgpu sys.c: drawing queue, environments and access to the GPU */

/* functions that depend on the way the GPU is reached, 0x40 bytes */
typedef struct {
    char *rcsid;
    int (*addque)();
    int (*addque2)();
    int (*clr)();
    int (*ctl)();
    int (*cwb)();
    int (*cwc)();
    int (*drs)();
    int (*dws)();
    int (*exeque)();
    int (*getctl)();
    int (*otc)();
    int (*param)();
    int (*reset)();
    u_long (*status)();
    int (*sync)();
} GPU_IFACE;

/* waiting drawing request, 0x60 bytes */
typedef struct {
    int (*func)();
    u_long *param; /* the data of the caller or data[] */
    int arg;
    u_long data[21];
} GPU_QUEUE;

typedef void (*GPU_CB)();

/* state of the library, 0x80 bytes */
typedef struct {
    u_char version;        /* 0x00 GPU type, result of _version */
    u_char mode;           /* 0x01 SetGraphQueue: 0 = no queue */
    u_char debug;          /* 0x02 SetGraphDebug */
    u_char reverse;        /* 0x03 mirrored picture */
    short w, h;            /* 0x04 size of the frame buffer */
    int flag;              /* 0x08 requests since the last call of cb */
    void (*cb)();          /* 0x0C DrawSyncCallback */
    DRAWENV draw;          /* 0x10 current environments */
    volatile DISPENV disp; /* 0x6C */
} GPU_CTL;

extern GPU_CTL GEnv;
/* members of GEnv under their own names: the code reaches them without the
   address of GEnv */
extern u_char GEnv_mode, GEnv_debug, GEnv_reverse;
extern short GEnv_w, GEnv_h;
extern u_char GEnv_draw[], GEnv_disp[];

extern u_char gpu_iface[];
extern GPU_IFACE *gpu_jtb;
extern int (*GPU_printf)();
extern int gpu_vram_w[], gpu_vram_h[]; /* by GPU type */
extern u_char gpu_hdots[];             /* video clocks of a pixel, by width */
extern u_short gpu_hrange[];           /* start and end of a line, by video mode and width */

extern volatile GPU_QUEUE _que[64];
extern volatile int _qin, _qout;
extern int _addque_mask, _exeque_mask, _reset_mask; /* saved interrupt masks */
extern int gpu_alarm_time, gpu_alarm_count;
extern u_char _ctlbuf[]; /* last value of each control command */

extern u_long gpu_ot_term[]; /* packet behind every ordering table */
extern u_long gpu_ot_term_tag;
extern u_long gpu_move_param[];
extern u_long gpu_clear_packet[];
extern u_long gpu_clear_restore[];

/* registers */
extern volatile u_long *GPU_DATA, *GPU_STATUS;
extern volatile u_long *D2_MADR, *D2_BCR, *D2_CHCR; /* DMA: packets */
extern volatile u_long *D6_MADR, *D6_BCR, *D6_CHCR; /* DMA: clear table */
extern volatile u_long *gpu_DPCR;

extern char str_ResetGraph_jtb[], str_ResetGraph[], str_SetGraphDebug[], str_SetGrapQue[];
extern char str_DrawSyncCallback[], str_SetDispMask[], str_DrawSync[];
extern char str_bad_RECT[], str_rect[], str_rect_caller[];
extern char str_ClearImage[], str_ClearImage2[], str_LoadImage[], str_LoadImage2[], str_StoreImage[], str_MoveImage[];
extern char str_ClearOTag[], str_ClearOTagR[], str_DrawOTag[];
extern char str_PutDrawEnv[], str_DrawOTagEnv[], str_PutDispEnv[], str_GPU_timeout[];

void checkRECT(char *s, RECT *r);
int _exeque();
int _version(int mode);
void _image2_callback(void);
void _memset(u_char *p, int c, int n);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", D_80010D1C);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_ResetGraph_jtb);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_ResetGraph);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_SetGraphDebug);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_SetGrapQue);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_DrawSyncCallback);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_SetDispMask);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_DrawSync);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_bad_RECT);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_rect);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_rect_caller);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_ClearImage);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_ClearImage2);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_LoadImage);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_StoreImage);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_MoveImage);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_ClearOTag);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_ClearOTagR);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_DrawOTag);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_PutDrawEnv);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_DrawOTagEnv);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_PutDispEnv);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_GPU_timeout);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu/sys", str_LoadImage2);

HANDWRITTEN_ASM(libpress_80052774);

int ResetGraph(int mode)
{
    u_char *p;

    switch (mode & 7) {
    case 0:
    case 3:
        printf(str_ResetGraph_jtb, gpu_iface, &GEnv);
    case 5:
        p = (u_char *)&GEnv;
        _memset(p, 0, 0x80);
        ResetCallback();
        GPU_cw((u_long)gpu_jtb & 0xFFFFFF);
        p[0] = _reset(mode);
        p[1] = 1;
        *(short *)(p + 4) = *(short *)&gpu_vram_w[*(volatile u_char *)p];
        *(short *)(p + 6) = *(short *)&gpu_vram_h[*(volatile u_char *)p];
        _memset(p + 0x10, -1, 0x5C);
        _memset(p + 0x6C, -1, 0x14);
        return *(volatile u_char *)p;
    }
    if (GEnv_debug >= 2)
        GPU_printf(str_ResetGraph, mode);
    return gpu_jtb->reset(1);
}

/* SetGraphDebug: the original reloads the level byte for the printf
   instead of reusing (u_char)level. Compiler, not source: matches as is with
   the GCC 2.8 "no -fforce-mem for zero/sign_extend of a MEM" backport
   (optabs.c emit_unop_insn + expr.c NOP_EXPR), see DECOMP_GUIDE.md */
int SetGraphDebug(int level)
{
    u_char *p = &GEnv_debug;
    int old = *p;

    *p = level;
    if (*p)
        GPU_printf(str_SetGraphDebug, p[0], p[-2], p[1]);
    return old;
}

int SetGraphQueue(int mode)
{
    u_char *p = &GEnv_mode;
    int old = *p;

    if (p[1] >= 2)
        GPU_printf(str_SetGrapQue, mode);
    if (mode != *p) {
        gpu_jtb->reset(1);
        *p = mode;
        DMACallback(2, 0);
    }
    return old;
}

int GetGraphDebug(void)
{
    return GEnv_debug;
}

GPU_CB DrawSyncCallback(GPU_CB func)
{
    u_char *p = &GEnv_debug;
    GPU_CB old;

    if (*p >= 2)
        GPU_printf(str_DrawSyncCallback, func);
    old = *(GPU_CB *)(p + 10);
    *(GPU_CB *)(p + 10) = func;
    return old;
}

void SetDispMask(int mask)
{
    u_char *p = &GEnv_debug;

    if (*p >= 2)
        GPU_printf(str_SetDispMask, mask);
    if (mask == 0)
        _memset(p + 0x6A, -1, 20);
    gpu_jtb->ctl(mask ? 0x3000000 : 0x3000001);
}

int DrawSync(int mode)
{
    if (GEnv_debug >= 2) {
        GPU_printf(str_DrawSync, mode);
    }
    return gpu_jtb->sync(mode);
}

/* checkRECT: only the regs of the fn pointer and the 5th printf arg in the
   shared tail are swapped */
void checkRECT(char *s, RECT *r)
{
    u_char *p = &GEnv_debug;

    switch (*p) {
    case 1:
        if (r->w > *(short *)(p + 2) || r->w + r->x > *(short *)(p + 2)
            || r->y > *(short *)(p + 4) || r->y + r->h > *(short *)(p + 4)
            || r->w <= 0 || r->x < 0 || r->y < 0 || r->h <= 0) {
            GPU_printf(str_bad_RECT, s);
            GPU_printf(str_rect, r->x, r->y, r->w, r->h);
        }
        break;
    case 2:
        GPU_printf(str_rect_caller, s);
        GPU_printf(str_rect, r->x, r->y, r->w, r->h);
        break;
    }
}

int ClearImage(RECT *rect, u_char r, u_char g, u_char b)
{
    checkRECT(str_ClearImage, rect);
    return gpu_jtb->addque2(gpu_jtb->clr, rect, 8, (b << 16) | (g << 8) | r);
}

int ClearImage2(RECT *rect, u_char r, u_char g, u_char b)
{
    checkRECT(str_ClearImage2, rect);
    return gpu_jtb->addque2(gpu_jtb->clr, rect, 8, 0x80000000 | (b << 16) | (g << 8) | r);
}

int LoadImage(RECT *rect, u_long *p)
{
    checkRECT(str_LoadImage, rect);
    return gpu_jtb->addque2(gpu_jtb->dws, rect, 8, p);
}

int StoreImage(RECT *rect, u_long *p)
{
    checkRECT(str_StoreImage, rect);
    return gpu_jtb->addque2(gpu_jtb->drs, rect, 8, p);
}

int MoveImage(RECT *rect, int x, int y)
{
    checkRECT(str_MoveImage, rect);
    if (rect->w == 0 || rect->h == 0)
        return -1;
    gpu_move_param[0] = *(u_long *)&rect->x;
    gpu_move_param[1] = (y << 16) | (x & 0xFFFF);
    gpu_move_param[2] = *(u_long *)&rect->w;
    return gpu_jtb->addque2(gpu_jtb->cwc, gpu_move_param - 2, 20, 0);
}

u_long *ClearOTag(u_long *ot, int n)
{
    u_long *t;

    if (GEnv_debug >= 2) {
        GPU_printf(str_ClearOTag, ot, n);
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

u_long *ClearOTagR(u_long *ot, int n)
{
    u_long *t;

    if (GEnv_debug >= 2) {
        GPU_printf(str_ClearOTagR, ot, n);
    }
    gpu_jtb->otc(ot, n);
    t = &gpu_ot_term_tag;
    *t = ((u_long)gpu_ot_term & 0xFFFFFF) | 0x04000000;
    *ot = (u_long)t & 0xFFFFFF;
    return ot;
}

int DrawPrim(u_long *p)
{
    int len = getlen(p);

    gpu_jtb->sync(0);
    return gpu_jtb->cwb(p + 1, len);
}

int DrawOTag(u_long *p)
{
    if (GEnv_debug >= 2) {
        GPU_printf(str_DrawOTag, p);
    }
    return gpu_jtb->addque2(gpu_jtb->cwc, p, 0, 0);
}

DRAWENV *PutDrawEnv(DRAWENV *env)
{
    u_char *p = &GEnv_debug;

    if (*p >= 2)
        GPU_printf(str_PutDrawEnv, env);
    SetDrawEnv(&env->dr_env, env);
    env->dr_env.tag |= 0xFFFFFF;
    gpu_jtb->addque2(gpu_jtb->cwc, &env->dr_env, 0x40, 0);
    memcpy(p + 0xE, env, sizeof(DRAWENV));
    return env;
}

void DrawOTagEnv(u_long *ot, DRAWENV *env)
{
    u_char *p = &GEnv_debug;

    if (*p >= 2)
        GPU_printf(str_DrawOTagEnv, ot, env);
    SetDrawEnv(&env->dr_env, env);
    env->dr_env.tag = (env->dr_env.tag & 0xFF000000) | ((u_long)ot & 0xFFFFFF);
    gpu_jtb->addque2(gpu_jtb->cwc, &env->dr_env, 0x40, 0);
    memcpy(p + 0xE, env, sizeof(DRAWENV));
}

DRAWENV *GetDrawEnv(DRAWENV *env)
{
    memcpy(env, GEnv_draw, sizeof(DRAWENV));
    return env;
}

DISPENV *PutDispEnv(DISPENV *env)
{
    int hs, he, vs, ve;
    int mode = 0x08000000;
    int k;
    int d;
    int fits;
    volatile RECT *r;

    if (GEnv.debug >= 2)
        GPU_printf(str_PutDispEnv, env);
    gpu_jtb->ctl(0x05000000 | ((env->disp.y & 0x3FF) << 10) | (env->disp.x & 0x3FF));
    r = &GEnv.disp.disp;
    if (*(long *)&GEnv.disp.isinter != *(long *)&env->isinter
        || r->x != env->disp.x || r->y != env->disp.y
        || r->w != env->disp.w || r->h != env->disp.h) {
        env->pad0 = GetVideoMode();
        if (env->pad0 == 1)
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
            hs = (hs < 0x21C) ? 0x21C : ((hs > 0xC94) ? 0xC94 : hs);
            he = (he < hs + gpu_hdots[k] * 4) ? hs + gpu_hdots[k] * 4 : ((he > 0xCBC) ? 0xCBC : he);
            vs = (vs < 0x13) ? 0x13 : ((vs > 0x12F) ? 0x12F : vs);
            ve = (ve < vs + 2) ? vs + 2 : ((ve > 0x131) ? 0x131 : ve);
        } else {
            hs = (hs < 0x1F4) ? 0x1F4 : ((hs > 0xCB2) ? 0xCB2 : hs);
            he = (he < hs + gpu_hdots[k] * 4) ? hs + gpu_hdots[k] * 4 : ((he > 0xCDA) ? 0xCDA : he);
            vs = (vs < 0x10) ? 0x10 : ((vs > 0x101) ? 0x101 : vs);
            ve = (ve < vs + 2) ? vs + 2 : ((ve > 0x102) ? 0x102 : ve);
        }
        gpu_jtb->ctl(0x06000000 | ((he & 0xFFF) << 12) | (hs & 0xFFF));
        gpu_jtb->ctl(0x07000000 | ((ve & 0x3FF) << 10) | (vs & 0x3FF));
    }
    memcpy(&GEnv.disp, env, sizeof(DISPENV));
    return env;
}

DISPENV *GetDispEnv(DISPENV *env)
{
    memcpy(env, GEnv_disp, sizeof(DISPENV));
    return env;
}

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
    p->code[0] = get_ofs(((short *)ofs)[0], ((short *)ofs)[1]);
    p->code[1] = 0;
}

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
    p[6] = 0xE6000000;
    len = 7;
    if (env->isbg) {
        r.x = env->clip.x;
        r.y = env->clip.y;
        r.w = env->clip.w;
        r.h = env->clip.h;
        r.w = (r.w < 0) ? 0 : ((r.w > GEnv_w - 1) ? GEnv_w - 1 : r.w);
        r.h = (r.h < 0) ? 0 : ((r.h > GEnv_h - 1) ? GEnv_h - 1 : r.h);
        r.x -= env->ofs[0];
        r.y -= env->ofs[1];
        p[len++] = 0x60000000 | (env->b0 << 16) | (env->g0 << 8) | env->r0;
        p[len++] = *(u_long *)&r.x;
        p[len++] = *(u_long *)&r.w;
    }
    setlen(p, len - 1);
}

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
    p[6] = 0xE6000000;
    len = 7;
    if (env->isbg) {
        r.x = env->clip.x;
        r.y = env->clip.y;
        r.w = env->clip.w;
        r.h = env->clip.h;
        r.w = (r.w < 0) ? 0 : ((r.w > GEnv_w - 1) ? GEnv_w - 1 : r.w);
        r.h = (r.h < 0) ? 0 : ((r.h > GEnv_h - 1) ? GEnv_h - 1 : r.h);
        if ((r.x & 0x3F) || (r.w & 0x3F)) {
            r.x -= env->ofs[0];
            r.y -= env->ofs[1];
            p[len++] = 0x60000000 | (env->b0 << 16) | (env->g0 << 8) | env->r0;
            p[len++] = *(u_long *)&r.x;
            p[len++] = *(u_long *)&r.w;
        } else {
            p[len++] = 0x02000000 | (env->b0 << 16) | (env->g0 << 8) | env->r0;
            p[len++] = *(u_long *)&r.x;
            p[len++] = *(u_long *)&r.w;
        }
    }
    setlen(p, len - 1);
}

u_long get_mode(int dfe, int dtd, int tpage)
{
    return ((dtd) ? 0xE1000200 : 0xE1000000) | ((dfe) ? 0x400 : 0) | (tpage & 0x9FF);
}

/* get_cs: with the cx/cy locals the y half matches (lh test, lhu value).
   For x, cse folds the first sext onto the incoming a0 copy, so x's raw
   value lands in a2 and its sext in a0 (target: raw a0, sext a2) */
u_long get_cs(short x, short y)
{
    short cy;

    x = (x < 0) ? 0 : ((x > GEnv_w - 1) ? GEnv_w - 1 : x);
    cy = (y < 0) ? 0 : ((y > GEnv_h - 1) ? GEnv_h - 1 : y);
    return 0xE3000000 | ((cy & 0x3FF) << 10) | (x & 0x3FF);
}

/* get_ce: same problems as get_cs */
u_long get_ce(short x, short y)
{
    short cy;

    x = (x < 0) ? 0 : ((x > GEnv_w - 1) ? GEnv_w - 1 : x);
    cy = (y < 0) ? 0 : ((y > GEnv_h - 1) ? GEnv_h - 1 : y);
    return 0xE4000000 | ((cy & 0x3FF) << 10) | (x & 0x3FF);
}

u_long get_ofs(int x, int y)
{
    return 0xE5000000 | ((y & 0x7FF) << 11) | (x & 0x7FF);
}

u_long get_tw(RECT *tw)
{
    u_long pat[4];

    if (tw) {
        pat[0] = (tw->x & 0xFF) >> 3;
        pat[2] = (-tw->w & 0xFF) >> 3;
        pat[1] = (tw->y & 0xFF) >> 3;
        pat[3] = (-tw->h & 0xFF) >> 3;
        return 0xE2000000 | (pat[1] << 15) | (pat[0] << 10) | (pat[3] << 5) | pat[2];
    }
    return 0;
}

u_long _status(void)
{
    return *GPU_STATUS;
}

int _otc(u_long *ot, int n)
{
    *gpu_DPCR |= 0x08000000;
    *D6_CHCR = 0;
    *D6_MADR = (u_long)&ot[n - 1];
    *D6_BCR = n;
    *D6_CHCR = 0x11000002;
    set_alarm();
    while (*D6_CHCR & 0x01000000) {
        if (get_alarm()) {
            return -1;
        }
    }
    return n;
}

int _clr(RECT *rect, u_long color)
{
    rect->w = (rect->w < 0) ? 0 : ((rect->w > GEnv_w - 1) ? GEnv_w - 1 : rect->w);
    rect->h = (rect->h < 0) ? 0 : ((rect->h > GEnv_h - 1) ? GEnv_h - 1 : rect->h);
    if ((rect->x & 0x3F) || (rect->w & 0x3F)) {
        gpu_clear_packet[0] = ((u_long)gpu_clear_restore & 0xFFFFFF) | 0x08000000;
        gpu_clear_packet[1] = 0xE3000000;
        gpu_clear_packet[2] = 0xE4FFFFFF;
        gpu_clear_packet[3] = 0xE5000000;
        gpu_clear_packet[4] = 0xE6000000;
        gpu_clear_packet[5] = (*GPU_STATUS & 0x7FF) | 0xE1000000 | ((color >> 31) << 10);
        gpu_clear_packet[6] = (color & 0xFFFFFF) | 0x60000000;
        gpu_clear_packet[7] = *(u_long *)&rect->x;
        gpu_clear_packet[8] = *(u_long *)&rect->w;
        gpu_clear_restore[0] = 0x3FFFFFF;
        gpu_clear_restore[1] = _param(3) | 0xE3000000;
        gpu_clear_restore[2] = _param(4) | 0xE4000000;
        gpu_clear_restore[3] = _param(5) | 0xE5000000;
    } else {
        gpu_clear_packet[0] = 0x5FFFFFF;
        gpu_clear_packet[1] = 0xE6000000;
        gpu_clear_packet[2] = (*GPU_STATUS & 0x7FF) | 0xE1000000 | ((color >> 31) << 10);
        gpu_clear_packet[3] = (color & 0xFFFFFF) | 0x02000000;
        gpu_clear_packet[4] = *(u_long *)&rect->x;
        gpu_clear_packet[5] = *(u_long *)&rect->w;
    }
    _cwc(gpu_clear_packet);
    return 0;
}

int _dws(RECT *rect, u_long *p)
{
    int size;
    int n;
    int nblk;
    int mode = 0;

    set_alarm();
    rect->w = (rect->w < 0) ? 0 : ((rect->w > GEnv_w) ? GEnv_w : rect->w);
    rect->h = (rect->h < 0) ? 0 : ((rect->h > GEnv_h) ? GEnv_h : rect->h);
    size = (rect->w * rect->h + 1) / 2;
    if (size <= 0)
        return -1;
    n = size % 16;
    nblk = size / 16;
    while (!(*GPU_STATUS & 0x04000000)) {
        if (get_alarm())
            return -1;
    }
    *GPU_STATUS = 0x04000000;
    *GPU_DATA = 0x01000000;
    *GPU_DATA = mode ? 0xB0000000 : 0xA0000000;
    *GPU_DATA = *(u_long *)&rect->x;
    *GPU_DATA = *(u_long *)&rect->w;
    for (n--; n != -1; n--)
        *GPU_DATA = *p++;
    if (nblk) {
        *GPU_STATUS = 0x04000002;
        *D2_MADR = (u_long)p;
        *D2_BCR = (nblk << 16) | 0x10;
        *D2_CHCR = 0x01000201;
    }
    return 0;
}

int _drs(RECT *rect, u_long *p)
{
    int size;
    int n;
    int nblk;

    set_alarm();
    rect->w = (rect->w < 0) ? 0 : ((rect->w > GEnv_w) ? GEnv_w : rect->w);
    rect->h = (rect->h < 0) ? 0 : ((rect->h > GEnv_h) ? GEnv_h : rect->h);
    size = (rect->w * rect->h + 1) / 2;
    if (size <= 0)
        return -1;
    n = size % 16;
    nblk = size / 16;
    while (!(*GPU_STATUS & 0x04000000)) {
        if (get_alarm())
            return -1;
    }
    *GPU_STATUS = 0x04000000;
    *GPU_DATA = 0x01000000;
    *GPU_DATA = 0xC0000000;
    *GPU_DATA = *(u_long *)&rect->x;
    *GPU_DATA = *(u_long *)&rect->w;
    while (!(*GPU_STATUS & 0x08000000)) {
        if (get_alarm())
            return -1;
    }
    for (n--; n != -1; n--)
        *p++ = *GPU_DATA;
    if (nblk) {
        *GPU_STATUS = 0x04000003;
        *D2_MADR = (u_long)p;
        *D2_BCR = (nblk << 16) | 0x10;
        *D2_CHCR = 0x01000200;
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

    *GPU_STATUS = 0x04000000;
    if (n != 0) {
        do {
            *GPU_DATA = *p++;
        } while (--i != -1);
    }
    return 0;
}

void _cwc(u_long addr)
{
    *GPU_STATUS = 0x04000002;
    *D2_MADR = addr;
    *D2_BCR = 0;
    *D2_CHCR = 0x01000401;
}

u_long _param(u_long n)
{
    *GPU_STATUS = n | 0x10000000;
    return *GPU_DATA & 0xFFFFFF;
}

int _addque(int (*func)(), u_long *param, int size)
{
    return _addque2(func, param, 0, size);
}

int _addque2(int (*func)(), u_long *param, int len, int arg)
{
    u_char *p;
    int i;

    set_alarm();
    while (((_qin + 1) & 0x3F) == _qout) {
        if (get_alarm())
            return -1;
        _exeque();
    }
    _addque_mask = SetIntrMask(0);
    p = (u_char *)&GEnv;
    *(int *)(p + 8) = 1;
    if (p[1] == 0 || (_qin == _qout && !(*D2_CHCR & 0x01000000) && *(int *)(p + 0xC) == 0)) {
        while (!(*GPU_STATUS & 0x04000000))
            ;
        func(param, arg);
        SetIntrMask(_addque_mask);
        return 0;
    }
    DMACallback(2, _exeque);
    if (len) {
        for (i = 0; i < len / 4; i++)
            _que[_qin].data[i] = param[i];
        _que[_qin].param = _que[_qin].data;
    } else {
        _que[_qin].param = param;
    }
    _que[_qin].arg = arg;
    _que[_qin].func = func;
    _qin = (_qin + 1) & 0x3F;
    SetIntrMask(_addque_mask);
    _exeque();
    return (_qin - _qout) & 0x3F;
}

int _exeque(void)
{
    u_char *p;
    GPU_CB cb;

    if (*D2_CHCR & 0x01000000)
        return 1;
    _exeque_mask = SetIntrMask(0);
    if (_qin != _qout && !(*D2_CHCR & 0x01000000)) {
        do {
            if (((_qout + 1) & 0x3F) == _qin && GEnv.cb == 0)
                DMACallback(2, 0);
            while (!(*GPU_STATUS & 0x04000000))
                ;
            _que[_qout].func(_que[_qout].param, _que[_qout].arg);
            _qout = (_qout + 1) & 0x3F;
        } while (_qin != _qout && !(*D2_CHCR & 0x01000000));
    }
    SetIntrMask(_exeque_mask);
    if (_qin == _qout && !(*D2_CHCR & 0x01000000)) {
        if (GEnv.flag && (cb = GEnv.cb)) {
            p = (u_char *)&GEnv;
            *(volatile int *)(p + 8) = 0;
            cb();
        }
    }
    return (_qin - _qout) & 0x3F;
}

/* Matches with the GCC 2.8 reorg.c find_dead_or_set_registers backport;
   stock 2.7.2 cc1 fills one beqz delay slot differently (li v0,3). */
int _reset(int mode)
{
    _reset_mask = SetIntrMask(0);
    _qin = _qout = 0;
    switch (mode & 7) {
    case 0:
    case 5:
        *D2_CHCR = 0x401;
        *gpu_DPCR |= 0x800;
        *GPU_STATUS = 0;
        _memset(_ctlbuf, 0, 0x100);
        _memset((u_char *)_que, 0, 0x1800);
        break;
    case 1:
    case 3:
        *D2_CHCR = 0x401;
        *gpu_DPCR |= 0x800;
        *GPU_STATUS = 0x02000000;
        *GPU_STATUS = 0x01000000;
        break;
    }
    SetIntrMask(_reset_mask);
    if (mode & 7)
        return 0;
    return _version(mode);
}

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
        while ((*D2_CHCR & 0x01000000) || !(*GPU_STATUS & 0x04000000)) {
            if (get_alarm())
                return -1;
        }
        return 0;
    }
    n = (_qin - _qout) & 0x3F;
    if (n)
        _exeque();
    return (((*D2_CHCR & 0x01000000) || !(*GPU_STATUS & 0x04000000)) && n == 0) ? 1 : n;
}

void set_alarm(void)
{
    gpu_alarm_time = VSync(-1) + 0xF0;
    gpu_alarm_count = 0;
}

/* get_alarm: matches with the GCC 2.8 MEM post-increment backport (scratch
   gcc-2.7.2.3-gcc28-backports.patch); stock 2.7.2 lacks the old-value copy */
int get_alarm(void)
{
    if (gpu_alarm_time < VSync(-1) || gpu_alarm_count++ > 0xF0000) {
        *GPU_STATUS;
        printf(str_GPU_timeout, (_qin - _qout) & 0x3F, *GPU_STATUS, *D2_CHCR, *D2_MADR);
        _reset_mask = SetIntrMask(0);
        _qin = _qout = 0;
        *D2_CHCR = 0x401;
        *gpu_DPCR |= 0x800;
        *GPU_STATUS = 0x02000000;
        *GPU_STATUS = 0x01000000;
        SetIntrMask(_reset_mask);
        return -1;
    }
    return 0;
}

int _version(int mode)
{
    *GPU_STATUS = 0x10000007;
    if ((*GPU_DATA & 0xFFFFFF) != 2) {
        *GPU_DATA = (*GPU_STATUS & 0x3FFF) | 0xE1001000;
        *GPU_DATA;
        return 0;
    }
    if (!(mode & 8)) {
        return 1;
    }
    *GPU_STATUS = 0x09000001;
    return 2;
}

/* LoadImage2 (set_alarm inlined) */
int LoadImage2(RECT *rect, u_long *p)
{
    checkRECT(str_LoadImage2, rect);
    gpu_alarm_time = VSync(-1) + 0xF0;
    gpu_alarm_count = 0;
    while ((*D2_CHCR & 0x01000000) || !(*GPU_STATUS & 0x04000000)) {
        if (get_alarm()) {
            return -1;
        }
    }
    DMACallback(2, _image2_callback);
    gpu_jtb->dws(rect, p);
    return 0;
}

/* StoreImage2 (set_alarm inlined) */
int StoreImage2(RECT *rect, u_long *p)
{
    checkRECT(str_StoreImage, rect);
    gpu_alarm_time = VSync(-1) + 0xF0;
    gpu_alarm_count = 0;
    while ((*D2_CHCR & 0x01000000) || !(*GPU_STATUS & 0x04000000)) {
        if (get_alarm()) {
            return -1;
        }
    }
    DMACallback(2, _image2_callback);
    gpu_jtb->drs(rect, p);
    return 0;
}

/* MoveImage2 (set_alarm inlined) */
int MoveImage2(RECT *rect, int x, int y)
{
    checkRECT(str_MoveImage, rect);
    gpu_alarm_time = VSync(-1) + 0xF0;
    gpu_alarm_count = 0;
    while ((*D2_CHCR & 0x01000000) || !(*GPU_STATUS & 0x04000000)) {
        if (get_alarm()) {
            return -1;
        }
    }
    DMACallback(2, _image2_callback);
    if (rect->w == 0 || rect->h == 0)
        return -1;
    gpu_move_param[0] = *(u_long *)&rect->x;
    gpu_move_param[1] = (y << 16) | (x & 0xFFFF);
    gpu_move_param[2] = *(u_long *)&rect->w;
    gpu_jtb->cwc(gpu_move_param - 2);
    return 0;
}

/* DrawOTag2 (set_alarm inlined) */
int DrawOTag2(u_long *p)
{
    if (GEnv_debug >= 2) {
        GPU_printf(str_DrawOTag, p);
    }
    gpu_alarm_time = VSync(-1) + 0xF0;
    gpu_alarm_count = 0;
    while ((*D2_CHCR & 0x01000000) || !(*GPU_STATUS & 0x04000000)) {
        if (get_alarm()) {
            return -1;
        }
    }
    DMACallback(2, _image2_callback);
    gpu_jtb->cwc(p);
    return 0;
}

void _image2_callback(void)
{
    DMACallback(2, _exeque);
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
