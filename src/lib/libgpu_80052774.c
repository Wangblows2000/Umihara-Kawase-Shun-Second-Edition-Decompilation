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
extern u_char D_8007CFC8, D_8007CFC9, D_8007CFCA, D_8007CFCB;
extern char D_80010DF8[];
extern char D_80010E30[], D_80010E3C[], D_80010E48[], D_80010E54[], D_80010E60[], D_80010E6C[], D_80010E84[], D_80010E9C[];
extern volatile u_long *D_8007D0CC, *D_8007D0D0, *D_8007D0D4, *D_8007D0D8, *D_8007D0DC;
extern u_char D_800B79F0[];
extern u_char D_800B7AF8[];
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
extern char D_80010EB0[], D_80010EC8[];
void func_80053EB4(u_long *p, DRAWENV_ *env);
extern char D_80010D88[], D_80010DB4[], D_80010DC8[], D_80010DE4[];
extern void *func_8005A534(int dma, void (*func)());
void func_800559FC(u_char *p, int c, int n);

INCLUDE_ASM("asm/nonmatchings/lib/libgpu_80052774", func_80052774);

INCLUDE_ASM("asm/nonmatchings/lib/libgpu_80052774", func_800527A4);

INCLUDE_ASM("asm/nonmatchings/lib/libgpu_80052774", func_80052AF4);

#ifdef NON_MATCHING
/* SetGraphDebug: the original reloads the level byte for the printf
   instead of reusing (u_char)level */
int func_80052C68(int level)
{
    u_char *p = &D_8007CFCA;
    int old = *p;

    *p = level;
    if (*p)
        D_8007CFC4(D_80010D88, p[0], p[-2], p[1]);
    return old;
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libgpu_80052774", func_80052C68);
#endif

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

INCLUDE_ASM("asm/nonmatchings/lib/libgpu_80052774", func_800536A0);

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

INCLUDE_ASM("asm/nonmatchings/lib/libgpu_80052774", func_80053CBC);

INCLUDE_ASM("asm/nonmatchings/lib/libgpu_80052774", func_80053EB4);

/* get_mode */
u_long func_80054124(int dfe, int dtd, int tpage)
{
    return ((dtd) ? 0xE1000200 : 0xE1000000) | ((dfe) ? 0x400 : 0) | (tpage & 0x9FF);
}

#ifdef NON_MATCHING
/* get_cs: the frame goes away with the GCC 2.8 combine backport (scratch
   gcc-2.7.2.3-gcc28-backports.patch); the original still loads the width
   twice (lh for the test, lhu for the clamped value) where this reuses lh */
u_long func_80054144(short x, short y)
{
    x = (x < 0) ? 0 : ((x > D_8007CFCC - 1) ? D_8007CFCC - 1 : x);
    y = (y < 0) ? 0 : ((y > D_8007CFCE - 1) ? D_8007CFCE - 1 : y);
    return 0xE3000000 | ((y & 0x3FF) << 10) | (x & 0x3FF);
}
#else
INCLUDE_ASM("asm/nonmatchings/lib/libgpu_80052774", func_80054144);
#endif

#ifdef NON_MATCHING
/* get_ce: same problems as get_cs */
u_long func_800541DC(short x, short y)
{
    x = (x < 0) ? 0 : ((x > D_8007CFCC - 1) ? D_8007CFCC - 1 : x);
    y = (y < 0) ? 0 : ((y > D_8007CFCE - 1) ? D_8007CFCE - 1 : y);
    return 0xE4000000 | ((y & 0x3FF) << 10) | (x & 0x3FF);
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

INCLUDE_ASM("asm/nonmatchings/lib/libgpu_80052774", func_80054408);

INCLUDE_ASM("asm/nonmatchings/lib/libgpu_80052774", func_80054638);

INCLUDE_ASM("asm/nonmatchings/lib/libgpu_80052774", func_80054874);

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

INCLUDE_ASM("asm/nonmatchings/lib/libgpu_80052774", func_80054C08);

INCLUDE_ASM("asm/nonmatchings/lib/libgpu_80052774", func_80054EB8);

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
        func_800559FC(D_800B7AF8, 0, 0x1800);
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

extern void func_80054EB8();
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
