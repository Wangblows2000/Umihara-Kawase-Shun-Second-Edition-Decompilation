#include "lib.h"

/* PsyQ libgpu sys.c */

typedef struct {
    int (*f0)();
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

typedef struct {
    short x, y, w, h;
} RECT_;

typedef struct {
    unsigned addr : 24;
    unsigned len : 8;
} P_TAG_;

extern GPU_IFACE *D_8007CFC0;
extern int (*D_8007CFC4)();
extern u_char D_8007CFC9, D_8007CFCA, D_8007CFCB;
extern char D_80010DF8[];
extern char D_80010E30[], D_80010E3C[], D_80010E48[], D_80010E54[], D_80010E60[], D_80010E6C[], D_80010E84[], D_80010E9C[];
extern volatile u_long *D_8007D0CC, *D_8007D0D0, *D_8007D0D4, *D_8007D0D8, *D_8007D0DC;
extern u_char D_800B79F0[];
typedef struct {
    int (*func)();
    u_long *param;
    int arg;
    u_long data[21];
} GPU_QUEUE;
extern volatile GPU_QUEUE D_800B7AF8[];
extern int D_8007D0F8;
int func_80054EB8();
int func_8005A650(int mask);
int func_8005551C(int mode);
extern u_char D_8007CFD8[], D_8007D034[];
extern u_long D_8007D074[];
extern u_long D_8007D088;
extern void func_80052ED8(char *s, RECT_ *r);
extern short D_8007CFCC, D_8007CFCE;
extern int D_8007D104, D_8007D108;
extern volatile int D_8007D0F0, D_8007D0F4;
extern int D_8007D100;
extern volatile u_long *D_8007D0EC;
extern char D_80010EFC[], D_80010F30[];
void func_800559D4(void);
extern volatile u_long *D_8007D0E0, *D_8007D0E4, *D_8007D0E8;
extern u_long D_8007D068[];
extern char D_80010E0C[], D_80010E18[], D_80010E2C[];
typedef struct {
    RECT_ clip;
    short ofs[2];
    RECT_ tw;
    u_short tpage;
    u_char dtd, dfe, isbg, r0, g0, b0;
    u_long dr_env[16];
} DRAWENV_;
typedef struct {
    RECT_ disp;
    RECT_ screen;
    u_char isinter, isrgb24, pad0, pad1;
} DISPENV_;
typedef struct {
    u_char version, mode, debug, reverse;
    short w, h;
    int flag;
    void (*cb)();
    DRAWENV_ draw;
    volatile DISPENV_ disp;
} GPU_CTL;
extern GPU_CTL D_8007CFC8;
extern char D_80010EB0[], D_80010EC8[];
void func_80053EB4(void *dr, DRAWENV_ *env);
extern char D_80010D88[], D_80010DB4[], D_80010DC8[], D_80010DE4[];
extern void *func_8005A534(int dma, void (*func)());
void func_800559FC(u_char *p, int c, int n);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010D1C);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010D54);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010D74);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010D88);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010DB4);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010DC8);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010DE4);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010DF8);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010E0C);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010E18);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010E2C);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010E30);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010E3C);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010E48);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010E54);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010E60);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010E6C);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010E84);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010E9C);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010EB0);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010EC8);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010EE4);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010EFC);

INCLUDE_RODATA("asm/nonmatchings/lib/libgpu_80052774", D_80010F30);

INCLUDE_ASM("asm/nonmatchings/lib/libgpu_80052774", func_80052774);

INCLUDE_ASM("asm/nonmatchings/lib/libgpu_80052774", func_800527A4);

/* ResetGraph */
extern char D_80010D54[], D_80010D74[];
extern u_char D_8007CF80[];
extern int D_8007D048[], D_8007D054[];
int func_80052AF4(int mode)
{
    u_char *p;

    switch (mode & 7) {
    case 0:
    case 3:
        func_80050974(D_80010D54, D_8007CF80, &D_8007CFC8);
    case 5:
        p = (u_char *)&D_8007CFC8;
        func_800559FC(p, 0, 0x80);
        func_8005A4D4();
        func_80055A24((u_long)D_8007CFC0 & 0xFFFFFF);
        p[0] = func_80055118(mode);
        p[1] = 1;
        *(short *)(p + 4) = *(short *)&D_8007D048[*(volatile u_char *)p];
        *(short *)(p + 6) = *(short *)&D_8007D054[*(volatile u_char *)p];
        func_800559FC(p + 0x10, -1, 0x5C);
        func_800559FC(p + 0x6C, -1, 0x14);
        return *(volatile u_char *)p;
    }
    if (D_8007CFCA >= 2)
        D_8007CFC4(D_80010D74, mode);
    return D_8007CFC0->reset(1);
}

/* SetGraphDebug: the original reloads the level byte for the printf
   instead of reusing (u_char)level. Compiler, not source: matches as is with
   the GCC 2.8 "no -fforce-mem for zero/sign_extend of a MEM" backport
   (optabs.c emit_unop_insn + expr.c NOP_EXPR), see DECOMP_GUIDE.md */
int func_80052C68(int level)
{
    u_char *p = &D_8007CFCA;
    int old = *p;

    *p = level;
    if (*p)
        D_8007CFC4(D_80010D88, p[0], p[-2], p[1]);
    return old;
}

/* SetGraphQueue */
int func_80052CC4(int mode)
{
    u_char *p = &D_8007CFC9;
    int old = *p;

    if (p[1] >= 2)
        D_8007CFC4(D_80010DB4, mode);
    if (mode != *p) {
        D_8007CFC0->reset(1);
        *p = mode;
        func_8005A534(2, 0);
    }
    return old;
}

/* GetGraphDebug */
int func_80052D68(void)
{
    return D_8007CFCA;
}

/* DrawSyncCallback */
typedef void (*GPU_CB)();
GPU_CB func_80052D78(GPU_CB func)
{
    u_char *p = &D_8007CFCA;
    GPU_CB old;

    if (*p >= 2)
        D_8007CFC4(D_80010DC8, func);
    old = *(GPU_CB *)(p + 10);
    *(GPU_CB *)(p + 10) = func;
    return old;
}

/* SetDispMask */
void func_80052DD8(int mask)
{
    u_char *p = &D_8007CFCA;

    if (*p >= 2)
        D_8007CFC4(D_80010DE4, mask);
    if (mask == 0)
        func_800559FC(p + 0x6A, -1, 20);
    D_8007CFC0->ctl(mask ? 0x3000000 : 0x3000001);
}

/* DrawSync */
int func_80052E70(int mode)
{
    if (D_8007CFCA >= 2) {
        D_8007CFC4(D_80010DF8, mode);
    }
    return D_8007CFC0->sync(mode);
}

#ifdef NON_MATCHING
/* checkRECT: only the regs of the fn pointer and the 5th printf arg in the
   shared tail are swapped */
void func_80052ED8(char *s, RECT_ *r)
{
    u_char *p = &D_8007CFCA;

    switch (*p) {
    case 1:
        if (r->w > *(short *)(p + 2) || r->w + r->x > *(short *)(p + 2)
            || r->y > *(short *)(p + 4) || r->y + r->h > *(short *)(p + 4)
            || r->w <= 0 || r->x < 0 || r->y < 0 || r->h <= 0) {
            D_8007CFC4(D_80010E0C, s);
            D_8007CFC4(D_80010E18, r->x, r->y, r->w, r->h);
        }
        break;
    case 2:
        D_8007CFC4(D_80010E2C, s);
        D_8007CFC4(D_80010E18, r->x, r->y, r->w, r->h);
        break;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libgpu_80052774", func_80052ED8);
#endif

/* ClearImage */
int func_80052FF4(RECT_ *rect, u_char r, u_char g, u_char b)
{
    func_80052ED8(D_80010E30, rect);
    return D_8007CFC0->addque2(D_8007CFC0->clr, rect, 8, (b << 16) | (g << 8) | r);
}

/* ClearImage2 */
int func_80053084(RECT_ *rect, u_char r, u_char g, u_char b)
{
    func_80052ED8(D_80010E3C, rect);
    return D_8007CFC0->addque2(D_8007CFC0->clr, rect, 8, 0x80000000 | (b << 16) | (g << 8) | r);
}

/* LoadImage */
int func_8005311C(RECT_ *rect, u_long *p)
{
    func_80052ED8(D_80010E48, rect);
    return D_8007CFC0->addque2(D_8007CFC0->dws, rect, 8, p);
}

/* StoreImage */
int func_8005317C(RECT_ *rect, u_long *p)
{
    func_80052ED8(D_80010E54, rect);
    return D_8007CFC0->addque2(D_8007CFC0->drs, rect, 8, p);
}

/* MoveImage */
int func_800531DC(RECT_ *rect, int x, int y)
{
    func_80052ED8(D_80010E60, rect);
    if (rect->w == 0 || rect->h == 0)
        return -1;
    D_8007D068[0] = *(u_long *)&rect->x;
    D_8007D068[1] = (y << 16) | (x & 0xFFFF);
    D_8007D068[2] = *(u_long *)&rect->w;
    return D_8007CFC0->addque2(D_8007CFC0->cwc, D_8007D068 - 2, 20, 0);
}

/* ClearOTag */
u_long *func_80053294(u_long *ot, int n)
{
    u_long *t;

    if (D_8007CFCA >= 2) {
        D_8007CFC4(D_80010E6C, ot, n);
    }
    while (--n) {
        ((P_TAG_ *)ot)->len = 0;
        ((P_TAG_ *)ot)->addr = (u_long)(ot + 1);
        ot++;
    }
    t = &D_8007D088;
    *t = ((u_long)D_8007D074 & 0xFFFFFF) | 0x04000000;
    *ot = (u_long)t & 0xFFFFFF;
    return ot;
}

/* ClearOTagR */
u_long *func_8005335C(u_long *ot, int n)
{
    u_long *t;

    if (D_8007CFCA >= 2) {
        D_8007CFC4(D_80010E84, ot, n);
    }
    D_8007CFC0->otc(ot, n);
    t = &D_8007D088;
    *t = ((u_long)D_8007D074 & 0xFFFFFF) | 0x04000000;
    *ot = (u_long)t & 0xFFFFFF;
    return ot;
}

/* DrawPrim */
int func_80053408(u_long *p)
{
    int len = ((u_char *)p)[3];

    D_8007CFC0->sync(0);
    return D_8007CFC0->cwb(p + 1, len);
}

/* DrawOTag */
int func_80053464(u_long *p)
{
    if (D_8007CFCA >= 2) {
        D_8007CFC4(D_80010E9C, p);
    }
    return D_8007CFC0->addque2(D_8007CFC0->cwc, p, 0, 0);
}

/* PutDrawEnv */
DRAWENV_ *func_800534D4(DRAWENV_ *env)
{
    u_char *p = &D_8007CFCA;

    if (*p >= 2)
        D_8007CFC4(D_80010EB0, env);
    func_80053EB4(env->dr_env, env);
    env->dr_env[0] |= 0xFFFFFF;
    D_8007CFC0->addque2(D_8007CFC0->cwc, env->dr_env, 0x40, 0);
    func_80055A34(p + 0xE, env, 0x5C);
    return env;
}

/* DrawOTagEnv */
void func_80053594(u_long *ot, DRAWENV_ *env)
{
    u_char *p = &D_8007CFCA;

    if (*p >= 2)
        D_8007CFC4(D_80010EC8, ot, env);
    func_80053EB4(env->dr_env, env);
    env->dr_env[0] = (env->dr_env[0] & 0xFF000000) | ((u_long)ot & 0xFFFFFF);
    D_8007CFC0->addque2(D_8007CFC0->cwc, env->dr_env, 0x40, 0);
    func_80055A34(p + 0xE, env, 0x5C);
}

/* GetDrawEnv */
void *func_8005366C(void *env)
{
    func_80055A34(env, D_8007CFD8, 0x5C);
    return env;
}

#ifdef NON_MATCHING
/* PutDispEnv */
extern char D_80010EE4[];
extern u_char D_8007D0C4[];
extern u_short D_8007D09C[];
DISPENV_ *func_800536A0(DISPENV_ *env)
{
    int hs, he, vs, ve;
    int mode = 0x08000000;
    int k;
    int d;
    volatile RECT_ *r;

    if (D_8007CFC8.debug >= 2)
        D_8007CFC4(D_80010EE4, env);
    D_8007CFC0->ctl(0x05000000 | ((env->disp.y & 0x3FF) << 10) | (env->disp.x & 0x3FF));
    r = &D_8007CFC8.disp.disp;
    if (*(long *)&D_8007CFC8.disp.isinter != *(long *)&env->isinter
        || r->x != env->disp.x || r->y != env->disp.y
        || r->w != env->disp.w || r->h != env->disp.h) {
        env->pad0 = func_8005B018();
        if (env->pad0 == 1)
            mode |= 8;
        if (env->isrgb24)
            mode |= 0x10;
        if (env->isinter)
            mode |= 0x20;
        if (D_8007CFC8.reverse)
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
        if (env->disp.h > (env->pad0 == 0 ? 256 : 288))
            mode |= 0x24;
        D_8007CFC0->ctl(mode);
        env->pad0 = 8;
    }
    r = &D_8007CFC8.disp.screen;
    if (r->x != env->screen.x || r->y != env->screen.y
        || r->w != env->screen.w || r->h != env->screen.h
        || env->pad0 == 8) {
        env->pad0 = func_8005B018();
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
        hs = env->screen.x * D_8007D0C4[k] + D_8007D09C[(env->pad0 * 5 + k) * 2];
        d = D_8007D09C[(env->pad0 * 5 + k) * 2 + 1] - D_8007D09C[(env->pad0 * 5 + k) * 2];
        if (env->screen.w)
            d = (d * env->screen.w) >> 8;
        he = hs + d;
        if (env->pad0) {
            hs = (hs < 0x21C) ? 0x21C : ((hs > 0xC94) ? 0xC94 : hs);
            he = (he < hs + D_8007D0C4[k] * 4) ? hs + D_8007D0C4[k] * 4 : ((he > 0xCBC) ? 0xCBC : he);
            vs = (vs < 0x13) ? 0x13 : ((vs > 0x12F) ? 0x12F : vs);
            ve = (ve < vs + 2) ? vs + 2 : ((ve > 0x131) ? 0x131 : ve);
        } else {
            hs = (hs < 0x1F4) ? 0x1F4 : ((hs > 0xCB2) ? 0xCB2 : hs);
            he = (he < hs + D_8007D0C4[k] * 4) ? hs + D_8007D0C4[k] * 4 : ((he > 0xCDA) ? 0xCDA : he);
            vs = (vs < 0x10) ? 0x10 : ((vs > 0x101) ? 0x101 : vs);
            ve = (ve < vs + 2) ? vs + 2 : ((ve > 0x102) ? 0x102 : ve);
        }
        D_8007CFC0->ctl(0x06000000 | ((he & 0xFFF) << 12) | (hs & 0xFFF));
        D_8007CFC0->ctl(0x07000000 | ((ve & 0x3FF) << 10) | (vs & 0x3FF));
    }
    func_80055A34(&D_8007CFC8.disp, env, 0x14);
    return env;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libgpu_80052774", func_800536A0);
#endif

/* GetDispEnv */
void *func_80053B98(void *env)
{
    func_80055A34(env, D_8007D034, 0x14);
    return env;
}

/* GetODE */
int func_80053BCC(void)
{
    return D_8007CFC0->status() >> 31;
}

/* SetDrawArea */
void func_80053BFC(u_long *p, RECT_ *r)
{
    ((u_char *)p)[3] = 2;
    p[1] = func_80054144(r->x, r->y);
    p[2] = func_800541DC((short)(r->x + r->w - 1), (short)(r->y + r->h - 1));
}

/* SetDrawOffset */
void func_80053C7C(u_long *p, u_short *ofs)
{
    ((u_char *)p)[3] = 2;
    p[1] = func_80054274(((short *)ofs)[0], ((short *)ofs)[1]);
    p[2] = 0;
}

/* SetDrawEnv2 */
void func_80053CBC(void *dr, DRAWENV_ *env)
{
    u_long *p = dr;
    RECT_ r;
    int len;

    p[1] = func_80054144(env->clip.x, env->clip.y);
    p[2] = func_800541DC((short)(env->clip.w + env->clip.x - 1), (short)(env->clip.y + env->clip.h - 1));
    p[3] = func_80054274(env->ofs[0], env->ofs[1]);
    p[4] = func_80054124(env->dfe, env->dtd, env->tpage);
    p[5] = func_80054290(&env->tw);
    p[6] = 0xE6000000;
    len = 7;
    if (env->isbg) {
        r.x = env->clip.x;
        r.y = env->clip.y;
        r.w = env->clip.w;
        r.h = env->clip.h;
        r.w = (r.w < 0) ? 0 : ((r.w > D_8007CFCC - 1) ? D_8007CFCC - 1 : r.w);
        r.h = (r.h < 0) ? 0 : ((r.h > D_8007CFCE - 1) ? D_8007CFCE - 1 : r.h);
        r.x -= env->ofs[0];
        r.y -= env->ofs[1];
        p[len++] = 0x60000000 | (env->b0 << 16) | (env->g0 << 8) | env->r0;
        p[len++] = *(u_long *)&r.x;
        p[len++] = *(u_long *)&r.w;
    }
    ((u_char *)p)[3] = len - 1;
}

/* SetDrawEnv */
void func_80053EB4(void *dr, DRAWENV_ *env)
{
    u_long *p = dr;
    RECT_ r;
    int len;

    p[1] = func_80054144(env->clip.x, env->clip.y);
    p[2] = func_800541DC((short)(env->clip.w + env->clip.x - 1), (short)(env->clip.y + env->clip.h - 1));
    p[3] = func_80054274(env->ofs[0], env->ofs[1]);
    p[4] = func_80054124(env->dfe, env->dtd, env->tpage);
    p[5] = func_80054290(&env->tw);
    p[6] = 0xE6000000;
    len = 7;
    if (env->isbg) {
        r.x = env->clip.x;
        r.y = env->clip.y;
        r.w = env->clip.w;
        r.h = env->clip.h;
        r.w = (r.w < 0) ? 0 : ((r.w > D_8007CFCC - 1) ? D_8007CFCC - 1 : r.w);
        r.h = (r.h < 0) ? 0 : ((r.h > D_8007CFCE - 1) ? D_8007CFCE - 1 : r.h);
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
    ((u_char *)p)[3] = len - 1;
}

/* get_mode */
u_long func_80054124(int dfe, int dtd, int tpage)
{
    return ((dtd) ? 0xE1000200 : 0xE1000000) | ((dfe) ? 0x400 : 0) | (tpage & 0x9FF);
}

#ifdef NON_MATCHING
/* get_cs: with the cx/cy locals the y half matches (lh test, lhu value).
   For x, cse folds the first sext onto the incoming a0 copy, so x's raw
   value lands in a2 and its sext in a0 (target: raw a0, sext a2) */
u_long func_80054144(short x, short y)
{
    short cx, cy;

    cx = (x < 0) ? 0 : ((x > D_8007CFCC - 1) ? D_8007CFCC - 1 : x);
    cy = (y < 0) ? 0 : ((y > D_8007CFCE - 1) ? D_8007CFCE - 1 : y);
    return 0xE3000000 | ((cy & 0x3FF) << 10) | (cx & 0x3FF);
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libgpu_80052774", func_80054144);
#endif

#ifdef NON_MATCHING
/* get_ce: same problems as get_cs */
u_long func_800541DC(short x, short y)
{
    short cx, cy;

    cx = (x < 0) ? 0 : ((x > D_8007CFCC - 1) ? D_8007CFCC - 1 : x);
    cy = (y < 0) ? 0 : ((y > D_8007CFCE - 1) ? D_8007CFCE - 1 : y);
    return 0xE4000000 | ((cy & 0x3FF) << 10) | (cx & 0x3FF);
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libgpu_80052774", func_800541DC);
#endif

/* get_ofs */
u_long func_80054274(int x, int y)
{
    return 0xE5000000 | ((y & 0x7FF) << 11) | (x & 0x7FF);
}

/* get_tw */
u_long func_80054290(RECT_ *tw)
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

/* _status */
u_long func_80054310(void)
{
    return *D_8007D0D0;
}

/* _otc */
int func_80054328(u_long *ot, int n)
{
    *D_8007D0EC |= 0x08000000;
    *D_8007D0E8 = 0;
    *D_8007D0E0 = (u_long)&ot[n - 1];
    *D_8007D0E4 = n;
    *D_8007D0E8 = 0x11000002;
    func_800553A4();
    while (*D_8007D0E8 & 0x01000000) {
        if (func_800553D8()) {
            return -1;
        }
    }
    return n;
}

/* _clr */
extern u_long D_800B79A8[];
extern u_long D_800B79D0[];
int func_80054408(RECT_ *rect, u_long color)
{
    rect->w = (rect->w < 0) ? 0 : ((rect->w > D_8007CFCC - 1) ? D_8007CFCC - 1 : rect->w);
    rect->h = (rect->h < 0) ? 0 : ((rect->h > D_8007CFCE - 1) ? D_8007CFCE - 1 : rect->h);
    if ((rect->x & 0x3F) || (rect->w & 0x3F)) {
        D_800B79A8[0] = ((u_long)D_800B79D0 & 0xFFFFFF) | 0x08000000;
        D_800B79A8[1] = 0xE3000000;
        D_800B79A8[2] = 0xE4FFFFFF;
        D_800B79A8[3] = 0xE5000000;
        D_800B79A8[4] = 0xE6000000;
        D_800B79A8[5] = (*D_8007D0D0 & 0x7FF) | 0xE1000000 | ((color >> 31) << 10);
        D_800B79A8[6] = (color & 0xFFFFFF) | 0x60000000;
        D_800B79A8[7] = *(u_long *)&rect->x;
        D_800B79A8[8] = *(u_long *)&rect->w;
        D_800B79D0[0] = 0x3FFFFFF;
        D_800B79D0[1] = func_80054BB4(3) | 0xE3000000;
        D_800B79D0[2] = func_80054BB4(4) | 0xE4000000;
        D_800B79D0[3] = func_80054BB4(5) | 0xE5000000;
    } else {
        D_800B79A8[0] = 0x5FFFFFF;
        D_800B79A8[1] = 0xE6000000;
        D_800B79A8[2] = (*D_8007D0D0 & 0x7FF) | 0xE1000000 | ((color >> 31) << 10);
        D_800B79A8[3] = (color & 0xFFFFFF) | 0x02000000;
        D_800B79A8[4] = *(u_long *)&rect->x;
        D_800B79A8[5] = *(u_long *)&rect->w;
    }
    func_80054B6C(D_800B79A8);
    return 0;
}

/* _dws */
int func_80054638(RECT_ *rect, u_long *p)
{
    int size;
    int n;
    int nblk;
    int mode = 0;

    func_800553A4();
    rect->w = (rect->w < 0) ? 0 : ((rect->w > D_8007CFCC) ? D_8007CFCC : rect->w);
    rect->h = (rect->h < 0) ? 0 : ((rect->h > D_8007CFCE) ? D_8007CFCE : rect->h);
    size = (rect->w * rect->h + 1) / 2;
    if (size <= 0)
        return -1;
    n = size % 16;
    nblk = size / 16;
    while (!(*D_8007D0D0 & 0x04000000)) {
        if (func_800553D8())
            return -1;
    }
    *D_8007D0D0 = 0x04000000;
    *D_8007D0CC = 0x01000000;
    *D_8007D0CC = mode ? 0xB0000000 : 0xA0000000;
    *D_8007D0CC = *(u_long *)&rect->x;
    *D_8007D0CC = *(u_long *)&rect->w;
    for (n--; n != -1; n--)
        *D_8007D0CC = *p++;
    if (nblk) {
        *D_8007D0D0 = 0x04000002;
        *D_8007D0D4 = (u_long)p;
        *D_8007D0D8 = (nblk << 16) | 0x10;
        *D_8007D0DC = 0x01000201;
    }
    return 0;
}

/* _drs */
int func_80054874(RECT_ *rect, u_long *p)
{
    int size;
    int n;
    int nblk;

    func_800553A4();
    rect->w = (rect->w < 0) ? 0 : ((rect->w > D_8007CFCC) ? D_8007CFCC : rect->w);
    rect->h = (rect->h < 0) ? 0 : ((rect->h > D_8007CFCE) ? D_8007CFCE : rect->h);
    size = (rect->w * rect->h + 1) / 2;
    if (size <= 0)
        return -1;
    n = size % 16;
    nblk = size / 16;
    while (!(*D_8007D0D0 & 0x04000000)) {
        if (func_800553D8())
            return -1;
    }
    *D_8007D0D0 = 0x04000000;
    *D_8007D0CC = 0x01000000;
    *D_8007D0CC = 0xC0000000;
    *D_8007D0CC = *(u_long *)&rect->x;
    *D_8007D0CC = *(u_long *)&rect->w;
    while (!(*D_8007D0D0 & 0x08000000)) {
        if (func_800553D8())
            return -1;
    }
    for (n--; n != -1; n--)
        *p++ = *D_8007D0CC;
    if (nblk) {
        *D_8007D0D0 = 0x04000003;
        *D_8007D0D4 = (u_long)p;
        *D_8007D0D8 = (nblk << 16) | 0x10;
        *D_8007D0DC = 0x01000200;
    }
    return 0;
}

/* _ctl */
void func_80054AF4(u_long v)
{
    *D_8007D0D0 = v;
    D_800B79F0[v >> 24] = v;
}

/* _getctl */
int func_80054B18(int n)
{
    return D_800B79F0[n];
}

/* _cwb */
int func_80054B2C(u_long *p, int n)
{
    int i = n - 1;

    *D_8007D0D0 = 0x04000000;
    if (n != 0) {
        do {
            *D_8007D0CC = *p++;
        } while (--i != -1);
    }
    return 0;
}

/* _cwc */
void func_80054B6C(u_long addr)
{
    *D_8007D0D0 = 0x04000002;
    *D_8007D0D4 = addr;
    *D_8007D0D8 = 0;
    *D_8007D0DC = 0x01000401;
}

/* _param */
u_long func_80054BB4(u_long n)
{
    *D_8007D0D0 = n | 0x10000000;
    return *D_8007D0CC & 0xFFFFFF;
}

/* _addque */
int func_80054BE4(int (*func)(), u_long *param, int size)
{
    return func_80054C08(func, param, 0, size);
}

/* _addque2 */
int func_80054C08(int (*func)(), u_long *param, int len, int arg)
{
    u_char *p;
    int i;

    func_800553A4();
    while (((D_8007D0F0 + 1) & 0x3F) == D_8007D0F4) {
        if (func_800553D8())
            return -1;
        func_80054EB8();
    }
    D_8007D0F8 = func_8005A650(0);
    p = (u_char *)&D_8007CFC8;
    *(int *)(p + 8) = 1;
    if (p[1] == 0 || (D_8007D0F0 == D_8007D0F4 && !(*D_8007D0DC & 0x01000000) && *(int *)(p + 0xC) == 0)) {
        while (!(*D_8007D0D0 & 0x04000000))
            ;
        func(param, arg);
        func_8005A650(D_8007D0F8);
        return 0;
    }
    func_8005A534(2, func_80054EB8);
    if (len) {
        for (i = 0; i < len / 4; i++)
            D_800B7AF8[D_8007D0F0].data[i] = param[i];
        D_800B7AF8[D_8007D0F0].param = D_800B7AF8[D_8007D0F0].data;
    } else {
        D_800B7AF8[D_8007D0F0].param = param;
    }
    D_800B7AF8[D_8007D0F0].arg = arg;
    D_800B7AF8[D_8007D0F0].func = func;
    D_8007D0F0 = (D_8007D0F0 + 1) & 0x3F;
    func_8005A650(D_8007D0F8);
    func_80054EB8();
    return (D_8007D0F0 - D_8007D0F4) & 0x3F;
}

/* _exeque */
extern int D_8007D0FC;
int func_80054EB8(void)
{
    u_char *p;
    void (*cb)();

    if (*D_8007D0DC & 0x01000000)
        return 1;
    D_8007D0FC = func_8005A650(0);
    if (D_8007D0F0 != D_8007D0F4 && !(*D_8007D0DC & 0x01000000)) {
        do {
            if (((D_8007D0F4 + 1) & 0x3F) == D_8007D0F0 && D_8007CFC8.cb == 0)
                func_8005A534(2, 0);
            while (!(*D_8007D0D0 & 0x04000000))
                ;
            D_800B7AF8[D_8007D0F4].func(D_800B7AF8[D_8007D0F4].param, D_800B7AF8[D_8007D0F4].arg);
            D_8007D0F4 = (D_8007D0F4 + 1) & 0x3F;
        } while (D_8007D0F0 != D_8007D0F4 && !(*D_8007D0DC & 0x01000000));
    }
    func_8005A650(D_8007D0FC);
    if (D_8007D0F0 == D_8007D0F4 && !(*D_8007D0DC & 0x01000000)) {
        if (D_8007CFC8.flag && (cb = D_8007CFC8.cb)) {
            p = (u_char *)&D_8007CFC8;
            *(volatile int *)(p + 8) = 0;
            cb();
        }
    }
    return (D_8007D0F0 - D_8007D0F4) & 0x3F;
}

/* Matches with the GCC 2.8 reorg.c find_dead_or_set_registers backport;
   stock 2.7.2 cc1 fills one beqz delay slot differently (li v0,3). */
/* _reset */
int func_80055118(int mode)
{
    D_8007D100 = func_8005A650(0);
    D_8007D0F0 = D_8007D0F4 = 0;
    switch (mode & 7) {
    case 0:
    case 5:
        *D_8007D0DC = 0x401;
        *D_8007D0EC |= 0x800;
        *D_8007D0D0 = 0;
        func_800559FC(D_800B79F0, 0, 0x100);
        func_800559FC((u_char *)D_800B7AF8, 0, 0x1800);
        break;
    case 1:
    case 3:
        *D_8007D0DC = 0x401;
        *D_8007D0EC |= 0x800;
        *D_8007D0D0 = 0x02000000;
        *D_8007D0D0 = 0x01000000;
        break;
    }
    func_8005A650(D_8007D100);
    if (mode & 7)
        return 0;
    return func_8005551C(mode);
}

/* _sync */
int func_80055268(int mode)
{
    int n;

    if (mode == 0) {
        func_800553A4();
        while (D_8007D0F0 != D_8007D0F4) {
            func_80054EB8();
            if (func_800553D8())
                return -1;
        }
        while ((*D_8007D0DC & 0x01000000) || !(*D_8007D0D0 & 0x04000000)) {
            if (func_800553D8())
                return -1;
        }
        return 0;
    }
    n = (D_8007D0F0 - D_8007D0F4) & 0x3F;
    if (n)
        func_80054EB8();
    if (((*D_8007D0DC & 0x01000000) || !(*D_8007D0D0 & 0x04000000)) && n == 0)
        return 1;
    return n;
}

/* set_alarm */
void func_800553A4(void)
{
    D_8007D104 = func_8005A2B4(-1) + 0xF0;
    D_8007D108 = 0;
}

/* get_alarm: matches with the GCC 2.8 MEM post-increment backport (scratch
   gcc-2.7.2.3-gcc28-backports.patch); stock 2.7.2 lacks the old-value copy */
int func_800553D8(void)
{
    if (D_8007D104 < func_8005A2B4(-1) || D_8007D108++ > 0xF0000) {
        *D_8007D0D0;
        func_80050974(D_80010EFC, (D_8007D0F0 - D_8007D0F4) & 0x3F, *D_8007D0D0, *D_8007D0DC, *D_8007D0D4);
        D_8007D100 = func_8005A650(0);
        D_8007D0F0 = D_8007D0F4 = 0;
        *D_8007D0DC = 0x401;
        *D_8007D0EC |= 0x800;
        *D_8007D0D0 = 0x02000000;
        *D_8007D0D0 = 0x01000000;
        func_8005A650(D_8007D100);
        return -1;
    }
    return 0;
}

/* _version */
int func_8005551C(int mode)
{
    *D_8007D0D0 = 0x10000007;
    if ((*D_8007D0CC & 0xFFFFFF) != 2) {
        *D_8007D0CC = (*D_8007D0D0 & 0x3FFF) | 0xE1001000;
        *D_8007D0CC;
        return 0;
    }
    if (!(mode & 8)) {
        return 1;
    }
    *D_8007D0D0 = 0x09000001;
    return 2;
}

/* LoadImage2 (set_alarm inlined) */
int func_800555BC(RECT_ *rect, u_long *p)
{
    func_80052ED8(D_80010F30, rect);
    D_8007D104 = func_8005A2B4(-1) + 0xF0;
    D_8007D108 = 0;
    while ((*D_8007D0DC & 0x01000000) || !(*D_8007D0D0 & 0x04000000)) {
        if (func_800553D8()) {
            return -1;
        }
    }
    func_8005A534(2, func_800559D4);
    D_8007CFC0->dws(rect, p);
    return 0;
}

/* StoreImage2 (set_alarm inlined) */
int func_800556A8(RECT_ *rect, u_long *p)
{
    func_80052ED8(D_80010E54, rect);
    D_8007D104 = func_8005A2B4(-1) + 0xF0;
    D_8007D108 = 0;
    while ((*D_8007D0DC & 0x01000000) || !(*D_8007D0D0 & 0x04000000)) {
        if (func_800553D8()) {
            return -1;
        }
    }
    func_8005A534(2, func_800559D4);
    D_8007CFC0->drs(rect, p);
    return 0;
}

/* MoveImage2 (set_alarm inlined) */
int func_80055794(RECT_ *rect, int x, int y)
{
    func_80052ED8(D_80010E60, rect);
    D_8007D104 = func_8005A2B4(-1) + 0xF0;
    D_8007D108 = 0;
    while ((*D_8007D0DC & 0x01000000) || !(*D_8007D0D0 & 0x04000000)) {
        if (func_800553D8()) {
            return -1;
        }
    }
    func_8005A534(2, func_800559D4);
    if (rect->w == 0 || rect->h == 0)
        return -1;
    D_8007D068[0] = *(u_long *)&rect->x;
    D_8007D068[1] = (y << 16) | (x & 0xFFFF);
    D_8007D068[2] = *(u_long *)&rect->w;
    D_8007CFC0->cwc(D_8007D068 - 2);
    return 0;
}

/* DrawOTag2 (set_alarm inlined) */
int func_800558D8(u_long *p)
{
    if (D_8007CFCA >= 2) {
        D_8007CFC4(D_80010E9C, p);
    }
    D_8007D104 = func_8005A2B4(-1) + 0xF0;
    D_8007D108 = 0;
    while ((*D_8007D0DC & 0x01000000) || !(*D_8007D0D0 & 0x04000000)) {
        if (func_800553D8()) {
            return -1;
        }
    }
    func_8005A534(2, func_800559D4);
    D_8007CFC0->cwc(p);
    return 0;
}

void func_800559D4(void)
{
    func_8005A534(2, func_80054EB8);
}

/* memset2 */
void func_800559FC(u_char *p, int c, int n)
{
    int i = n - 1;

    if (n != 0) {
        do {
            *p++ = c;
        } while (--i != -1);
    }
}
