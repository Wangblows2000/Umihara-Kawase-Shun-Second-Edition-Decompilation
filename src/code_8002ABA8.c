#include "common.h"

/* object type descriptor (0x3C bytes) */
typedef struct ObjDef {
    short unk0;
    short unk2;             /* 0x02: sprite set index */
    int unk4;
    void (*unk8)(struct Obj *);  /* 0x08 */
    char padC[0x1E];
    short unk2A;            /* 0x2A */
    char pad2C[0xC];
    short unk38;            /* 0x38 */
    short unk3A;
} ObjDef;

typedef struct Obj {
    unsigned short unk0;    /* 0x00 */
    short pad2;
    int unk4;               /* 0x04 */
    int unk8;               /* 0x08 */
    int unkC;               /* 0x0C */
    int unk10;              /* 0x10 */
    int unk14;              /* 0x14 */
    short unk18;            /* 0x18 */
    short unk1A;            /* 0x1A */
    short unk1C;            /* 0x1C */
    short unk1E;            /* 0x1E */
    short unk20;            /* 0x20 */
    short unk22;            /* 0x22 */
    short unk24;            /* 0x24 */
    short unk26;            /* 0x26 */
    struct ObjDef *unk28;   /* 0x28 */
    short unk2C;            /* 0x2C */
    short unk2E;            /* 0x2E */
    short unk30;            /* 0x30 */
    short unk32;            /* 0x32 */
} Obj;

typedef struct {
    short a, b, c, d;
} Quad;

typedef struct {
    short x, y, w, h;
    unsigned short u, v;
    short tpage;
    unsigned short clut;
} SprDef;

short D_8007F3FC;
short D_8007F364;           /* current buffer index */
extern Quad D_800A4C80[];
extern SprDef D_80080390[];
extern short D_800A4060[];  /* camera x */
extern short D_800A40E8[];  /* camera y */
extern short D_800A4070[];
extern short D_800A40F8[];

void *func_80023B98(void *ot, short x, short y, short flags, SprDef *d);
void func_80055C84(void *p, int abe);
void *func_80024468(void *ot, short x, short y, short flags, SprDef *d, short ang, short sc);
void func_8003AD78(short id);
void func_8003A7EC(void *p, short a);
int func_80022D34(int dx, int dy);

extern short D_8006A0D8[];  /* sine table */
extern char D_80081430[];   /* player */
extern short D_8007F41C;    /* water level */

int func_8001AD60(Obj *o);
void func_80027640(Obj *o);
short func_80027504(Obj *o);
short func_80027548(Obj *o);

/* ordering-table slot of the current buffer; as an inline helper the
 * symbol+slot offset stays unfolded (lui/addiu sym; addiu pri*4) */
static inline unsigned int *getot(short pri) {
    return &D_8007FC30[D_8007F364].ot[pri];
}

int func_80027884(void);
void func_8002AE64(Obj *o, short mode);

extern short D_8007F3F4;
short D_8007F388;           /* map width */
unsigned char *D_8007F310;  /* collision map */
unsigned char *D_8007F318;

void func_8002ABA8(Obj *o) {
    o->unk2E = 0;
    o->unk32 = 0;
    func_80026F34(o);
}

void func_8002ABCC(void) {
    short i;

    D_8007F3FC = 3;
    for (i = 0; i < 3; i++) {
        D_800A4C80[i].a = 0;
        D_800A4C80[i].b = 0;
        D_800A4C80[i].c = -12;
        D_800A4C80[i].d = 0;
    }
}

short func_8002AC20(short a, short b, short c, short d) {
    if (D_8007F3FC >= 0x20) {
        return 1;
    }
    D_800A4C80[D_8007F3FC].a = a;
    D_800A4C80[D_8007F3FC].b = b;
    D_800A4C80[D_8007F3FC].c = c;
    D_800A4C80[D_8007F3FC].d = d;
    D_8007F3FC++;
    return D_8007F3FC - 1;
}

void func_8002AC70(Obj *o) {
    o->unk30 = (func_80027884() & 0x1FF) - 0x100;
    o->unk2E = (func_80027884() & 0x3F) + 0x5A;
    o->unk2C = (o->unk2C & ~7) | 1;
}

void func_8002ACC0(Obj *o) {
    int v = o->unk32;

    if (v != 0) {
        if (v >= 0) {
            v--;
        } else {
            v++;
        }
        o->unk32 = v;
    }
}

void func_8002ACF0(Obj *o) {
    SprDef *p;
    short x, y;
    unsigned char *prim;
    short v;
    int cy;

    p = &D_80080390[o->unk28->unk2];
    x = ((o->unk4 >> 8) - D_800A4070[0]) * 60 / 64 + 0xA0;
    y = ((o->unk8 >> 8) - (cy = D_800A40F8[0] - 16)) * 60 / 64 + 0x62;
    prim = func_80023B98(getot(32), x, y, o->unk0, &p[(o->unk1C >> 8) + 1]);
    if (prim != 0 && (o->unk2C & 7) == 2) {
        v = o->unk30 - 0x20;
        if (v < 0) {
            v = 0;
        }
        func_80055C84(prim, 0);
        prim[4] = v - 0x80;
        prim[5] = -0x80 - v / 2;
        prim[6] = -0x80 - v;
    }
}

INCLUDE_RODATA("asm/nonmatchings/code_8002ABA8", D_80010634);

extern u16 D_80069474[];
extern u16 D_80069480[];
extern short D_8006948C[];
void *func_80026200(int x, int y, int id, int flags);

/* same as func_8002F830 (code_8002F20C), inlined here */
static inline int func_8002AE64_wall(Obj *o, short dx) {
    int x; short col; short idx; x = o->unk4 >> 11; if (o->unk0 & 1) col = x - dx; else col = x + dx; if ((u16)col < (u16)D_8007F388) { idx = col + ((o->unk8 >> 11) + 8) * D_8007F388; for (col = 0; col < 8; col++) { if (D_8007F310[idx]) break; idx -= (u16)D_8007F388; } if (col < 8) goto found; } return 1; found: return 0;
}

void func_8002AE64(Obj *o, short mode) {
    char *pl;
    u16 flags;
    int vy;
    u16 v;

    pl = D_80081430;
    flags = o->unk0;
    vy = o->unk10;
    switch (o->unk2C & 0xF) {
    case 0:
    case 4:
        o->unkC = 0;
        if (o->unk0 & 2) {
            if (--o->unk2E <= 0) {
                o->unk2E = 0;
                o->unk30 = 0;
                o->unk2C++;
            }
        }
        o->unk1C = 0x600;
        break;
    case 1:
        if (o->unk0 & 2) {
            if (o->unk2E == 0 && ++o->unk30 >= 4 && (o->unk2C & 0xF0)) {
                o->unk0 ^= 2;
                o->unk2C = (o->unk2C & 0xFFF0) | 2;
                o->unk2E = D_80069474[(o->unk2C >> 4) & 0xF];
                break;
            }
            if (++o->unk2E >= 0x1E) {
                if (o->unk1A == 5) {
                    o->unk2E = 0;
                    o->unk30 = 0;
                    o->unk2C = (o->unk2C & 0xFFF0) | 3;
                    break;
                }
                o->unkC = (o->unk0 & 1) ? -0x180 : 0x180;
                o->unk10 = -0x800;
                o->unk2E = 6;
            } else {
                o->unkC = 0;
            }
            o->unk1C = 0x600;
        } else if (o->unk2E != 0) {
            o->unk2E--;
            o->unk1C = 0x700;
        } else {
            o->unk1C = 0x800;
        }
        break;
    case 2:
        o->unkC = 0;
        if (--o->unk2E == 0) {
            o->unk2E = 0x3C;
            o->unk2C &= 0xFFF0;
            break;
        }
        if ((o->unk2E & 0x1F) == 0) {
            if (func_80026200(o->unk4, o->unk8, o->unk22 + 1, (o->unk0 ^ 1) & 1)) {
                func_8003AD78(0x1D);
            }
        }
        o->unk1C = (o->unk2E & 8) ? 0x900 : 0xA00;
        break;
    case 3:
        switch (o->unk30) {
        case 0:
        default:
            if (++o->unk2E < 10) {
                o->unkC = 0;
            } else {
                o->unk2E = 0;
                o->unk30++;
            }
            break;
        case 1:
            o->unkC = (o->unk0 & 1) ? -0x180 : 0x180;
            if (++o->unk2E >= 0x14) {
                o->unk2E = 0;
                o->unk30++;
            }
            o->unk1C += 0x20;
            if (o->unk1C >= 0x600) {
                o->unk1C &= 0xFF;
            }
            break;
        case 2:
            o->unkC = (o->unk0 & 1) ? 0x180 : -0x180;
            if (++o->unk2E >= 0x14) {
                o->unk2E = 0x5A;
                o->unk1C = 0x600;
                o->unk2C = (o->unk2C & 0xFFF0) | 4;
                o->unk0 ^= 1;
                o->unk2C += 0x10;
                break;
            }
            o->unk1C -= 0x20;
            if (o->unk1C < 0) {
                o->unk1C = (o->unk1C & 0xFF) | 0x500;
            }
            break;
        }
        break;
    case 5:
        { int s; v = D_80069480[(unsigned char)o->unk2C >> 4]; if (o->unk0 & 1) s = -(short)v; else s = (short)v; o->unkC = s; }
        if (func_8002AE64_wall(o, 4)) {
            if ((o->unk2C & 0xF0) >= D_8006948C[mode]) {
                o->unk2C = (o->unk2C & 0xFFF0) | 7;
                o->unk2E = 0x1E;
            } else {
                o->unk2C++;
                o->unk2E = 0x78;
            }
        }
        o->unk1C += (short)D_80069480[(unsigned char)o->unk2C >> 4] >> 3;
        if (o->unk1C >= 0x600) {
            o->unk1C &= 0xFF;
        }
        break;
    case 6:
        o->unkC = 0;
        if (--o->unk2E == 0) {
            o->unk2E = 0;
            o->unk30 = 0;
            o->unk0 ^= 1;
            o->unk2C = (o->unk2C & 0xFFF0) | 1;
        }
        o->unk1C = 0x600;
        break;
    case 7:
        if (o->unk0 & 2) {
            o->unkC = 0;
            if (--o->unk2E == 0) {
                o->unkC = (o->unk0 & 1) ? -0x200 : 0x200;
                o->unk10 = -0x800;
                func_8003A7EC(pl, o->unk28->unk2A);
                o->unk2E = 6;
                D_8007F3F4++;
            }
            o->unk1C = 0x600;
        } else if (o->unk2E != 0) {
            o->unk2E--;
            o->unk1C = 0x700;
        } else {
            o->unk1C = 0x800;
        }
        break;
    }
    func_80027504(o);
    if ((o->unk0 & 2) && !(flags & 2) && vy >= 0x200) {
        func_8003AD78(0x1F);
    }
}

void func_80027900(Obj *o, int y, int a);

void func_8002B50C(Obj *o) {
    int y;
    int vy;
    int d;
    int r;
    short t;
    u16 st;

    st = o->unk2C;
    if (o->unk2C & 0x8000) {
        if (o->unk2C < -0x7FF0) {
            o->unk1C = (-0x7FF1 - st) * 32 + 0x100;
            if (o->unkC != 0) {
                if (o->unkC >= 0) {
                    o->unkC -= 16;
                    if (o->unkC < 0) {
                        o->unkC = 0;
                    }
                } else {
                    o->unkC += 16;
                    if (o->unkC >= 0) {
                        o->unkC = 0;
                    }
                }
            }
            if (--o->unk2C == 0x7FFF) {
                o->unk2C = 0x40;
                o->unk2E = 0;
                o->unk30 = 0;
                o->unk0 &= ~0x1000;
            }
        } else {
            o->unk1C = 0;
            if ((o->unk8 >> 8) >= D_8007F41C) {
                o->unk2C = -0x7FE0;
            } else if (o->unk0 & 2) {
                if (--o->unk2C >= -0x7FF0) {
                    t = o->unk2C + 0x7FF0;
                    o->unk10 = -(t << 6) - 0x100;
                } else {
                    o->unkC = 0;
                }
            }
        }
    } else {
        if (++o->unk30 > 0x708) {
            func_80027640(o);
            return;
        }
        y = o->unk8;
        vy = o->unk10;
        if (!(o->unk0 & 2)) {
            if ((y >> 8) >= D_8007F41C) {
                d = y - (D_8007F41C << 8) - 0x1800;
                if (d >= 0x800) {
                    d = 0x800;
                }
                if (d < -0x1000) {
                    d = -0x1000;
                }
                o->unk10 = vy - (d >> 6);
                if (o->unk10 >= -0x400 && o->unk10 < -0x200) {
                    o->unk10 = -0x200;
                }
                if (o->unk10 > 0x200) {
                    o->unk10 = 0x200;
                }
                if (vy >= 0) {
                    if (o->unk10 < 0) {
                        if (o->unkC == 0 || (u16)func_80027884() < 0x3000) {
                            o->unk0 ^= 1;
                        }
                        o->unkC = (o->unk0 & 1) ? -0x200 : 0x200;
                        o->unk2E = 0x14;
                    }
                }
                if (vy < 0) {
                    if (o->unk10 >= 0 && (u16)func_80027884() < 0x6000) {
                        o->unk10 = -0x480;
                    }
                }
                if (o->unkC != 0) {
                    if (o->unkC >= 0) {
                        o->unkC -= 4;
                        if (o->unkC < 0) {
                            o->unkC = 0;
                        }
                    } else {
                        o->unkC += 4;
                        if (o->unkC >= 0) {
                            o->unkC = 0;
                        }
                    }
                }
                if (o->unk2E != 0) {
                    o->unk2E--;
                    o->unk1C = 0xA00;
                } else {
                    o->unk1C = 0x900;
                }
                if (func_80027548(o)) {
                    func_80027640(o);
                    return;
                }
            } else {
                o->unk1C = 0x700;
                if (o->unk10 < -0xFF) {
                    o->unk1C = 0x600;
                }
                if (o->unk10 >= 0x100) {
                    o->unk1C = 0x800;
                }
                if (func_80027504(o)) {
                    func_80027640(o);
                    return;
                }
            }
            if (o->unk10 > 0x200) {
                func_80027900(o, y, 2);
            }
            return;
        }
        if (--o->unk2C >= 0) {
            o->unk10 = 0;
            o->unkC = 0;
            d = o->unk2C & 0x1F;
            if (d >= 0x10) {
                if (d == 0x1F) {
                    func_8003AD78(0x1E);
                }
                o->unk1C = (o->unk2C & 4) ? 0x400 : 0x500;
            } else {
                o->unk1C = 0x300;
            }
        } else {
            r = func_80027884();
            t = ((u16)r >= 0x4000) ? 0x10 : 0x60;
            o->unk2C = t;
            if ((r & 0xFF) < 0x40) {
                o->unk0 ^= 1;
            }
            o->unkC = (o->unk0 & 1) ? -0x180 : 0x180;
            o->unk10 = -0x500;
            o->unk1C = 0x600;
        }
    }
    if (func_80027504(o)) {
        func_80027640(o);
    }
}

typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short w, h;
} SPRT;

typedef struct {
    short v[24];
} Pat24;

extern Pat24 D_80010634;
extern short D_8007F3F0;
extern short D_800A4140[][0x200];
void func_80055D14(void *p);
void func_80055C54(void *p, int abr);
unsigned short func_80055BB4(int x, int y);
void func_80055BD4(void *ot, void *p);
unsigned short func_80055B74(int tp, int abr, int x, int y);
void func_80055D54(void *p, int dfe, int dtd, int tpage, void *tw);

void func_8002B994(Obj *o) {
    short cols[8];
    Pat24 tbl;
    short idx, n, y8;
    short i, k, j, m, l, start;
    short bl, len, best;
    short sy, h;
    short x;
    SPRT *s;

    tbl = D_80010634;
    idx = (o->unk8 >> 11) * D_8007F388 + (o->unk4 >> 11) - 1;
    n = o->unk2C >> 3;
    if (n != 0) {
        n++;
    }
    x = ((o->unk4 >> 8) - D_800A4070[0]) * 60 / 64 + 0x96;
    y8 = o->unk8 >> 8;
    if ((u16)(x + 0x20) >= 0x160) {
        return;
    }
    i = 0;
    while (n != 0) {
        start = i;
        for (k = 0; k < 8 && i < n; k++, i++, idx += D_8007F388) {
            cols[k] = 2;
            if (i == n - 1) {
                cols[k] = 3;
            }
            if (i == 0) {
                cols[k] = 1;
            }
            cols[k] |= (i & 1) << 2;
            if (D_8007F310[idx - D_8007F388]) {
                cols[k] |= 8;
            }
            if (D_8007F310[idx]) {
                cols[k] = 0;
            }
        }
        for (j = 0; j < k; j += len) {
            bl = 0;
            best = 0;
            for (m = 0; m < 24; m++) {
                if (cols[j] == 0 || cols[j] == tbl.v[m]) {
                    for (l = 1; m + l < 24 && start + l < n; l++) {
                        if (cols[j + l] == 0) {
                            l++;
                            break;
                        }
                        if (cols[j + l] != tbl.v[m + l]) {
                            break;
                        }
                    }
                    if (start + j + l < n && l >= 2) {
                        l &= ~1;
                    }
                    if (bl < l) {
                        bl = l;
                        best = m;
                    }
                }
            }
            len = bl;
            if (len != 0) {
                if (cols[j] == 0) {
                    j++;
                    bl--;
                }
                if (bl != 0 && cols[j + bl - 1] == 0) {
                    bl--;
                }
            }
            sy = (y8 - D_800A40F8[0]) * 60 / 64 + (short)((start + j) * 15 / 2 + 0x70);
            if (bl != 0) {
                h = (bl * 15 + 1) / 2;
                if (sy + h >= 0 && sy < 0xE0) {
                    if ((unsigned)(D_8007F3F0 + 10) <= 0x200) {
                        {
                            int p = (int)&D_800A4140[0][D_8007F3F0];
                            s = (SPRT *)(int)D_8007F364;
                            s = (SPRT *)((int)s << 10);
                            s = (SPRT *)((int)s + p);
                        }
                        D_8007F3F0 = D_8007F3F0 + 10;
                        func_80055D14(s);
                        func_80055C84(s, 1);
                        func_80055C54(s, 0);
                        s->x0 = x;
                        s->y0 = sy;
                        s->w = 0x14;
                        s->h = h;
                        s->u0 = 0x66;
                        s->v0 = best * 15 / 2;
                        s->clut = func_80055BB4(0xB0, 0x1E2);
                        func_80055BD4(&D_8007FC30[D_8007F364].ot[32], s);
                    }
                }
            }
            if (len == 0) {
                return;
            }
        }
        if (i >= n) {
            break;
        }
    }
    {
        if ((unsigned)(D_8007F3F0 + 6) <= 0x200) {
            {
                int p = (int)&D_800A4140[0][D_8007F3F0];
                s = (SPRT *)(int)D_8007F364;
                s = (SPRT *)((int)s << 10);
                s = (SPRT *)((int)s + p);
            }
            D_8007F3F0 = D_8007F3F0 + 6;
            func_80055D54(s, 0, 0, func_80055B74(0, 0, 0x240, 0), 0);
            func_80055BD4(&D_8007FC30[D_8007F364].ot[32], s);
        }
    }
}

Obj *func_80026428(int x, int y, short type);

void func_8002C014(Obj *o) {
    short t;
    short idx;

    if (D_8007F3F4 != 0 && o->unk2C < o->unk30) {
        o->unk2C++;
        if ((o->unk2C & 7) == 7) {
            t = o->unk2C >> 3;
            idx = ((o->unk8 >> 11) + t) * D_8007F388 + (o->unk4 >> 11) - 1;
            if (D_8007F310[idx] == 0 && D_8007F310[idx + 1] == 0) {
                D_8007F318[idx] = 1;
                D_8007F318[idx + 1] = 0;
                func_80026428(o->unk4, o->unk8 + ((t + 1) << 11), 0);
            }
        }
    }
}


extern short D_80069490[];  /* animation script: (state, frames) pairs */
extern short D_8007F3F6;
void *func_80026200(int x, int y, int id, int flags);

/* the walk-cycle tail is duplicated in every state of the original
 * (only the final unk1C store is cross-jumped), so it is a macro */
#define WALK_ANIM(o)                                        \
    if (!((o)->unk30 & 0xF)) {                              \
        (o)->unk1C = 0xF00;                                 \
    } else {                                                \
        if ((o)->unkC > 0) {                                \
            (o)->unk0 &= ~1;                                \
        }                                                   \
        if ((o)->unkC < 0) {                                \
            (o)->unk0 |= 1;                                 \
        }                                                   \
        (o)->unk1C += 0x30;                                 \
        if ((o)->unk1C < 0x900) {                           \
            (o)->unk1C = ((o)->unk1C & 0xFF) | 0xE00;       \
        }                                                   \
        if ((o)->unk1C >= 0xF00) {                          \
            (o)->unk1C = ((o)->unk1C & 0xFF) | 0x900;       \
        }                                                   \
    }

#define FRICTION(o, d)                                      \
    if ((o)->unkC >= 0) {                                   \
        (o)->unkC -= (d);                                   \
        if ((o)->unkC < 0) {                                \
            (o)->unkC = 0;                                  \
        }                                                   \
    } else {                                                \
        (o)->unkC += (d);                                   \
        if ((o)->unkC >= 0) {                               \
            (o)->unkC = 0;                                  \
        }                                                   \
    }

#define APPROACH(o, lim)                                    \
    if ((o)->unkC >= (lim)) {                               \
        (o)->unkC -= 0x60;                                  \
        if ((o)->unkC < (lim)) {                            \
            (o)->unkC = (lim);                              \
        }                                                   \
    } else {                                                \
        (o)->unkC += 0x60;                                  \
        if ((o)->unkC >= (lim)) {                           \
            (o)->unkC = (lim);                              \
        }                                                   \
    }

void func_8002C0F8(Obj *o) {
    short st;
    short i;
    int lim;

    if (o->unk0 & 2) {
        o->unk30 = (o->unk30 & 0xFFF0) + 7;
    } else if (o->unk30 & 0xF) {
        o->unk30--;
    }
    i = o->unk2C;
    if (o->unk2E > 0 && --o->unk2E == 0) {
        o->unk2C = (i += 2);
        o->unk2E = D_80069490[i + 1];
    }
    st = D_80069490[i];
    if (st < 4 || st == 15) {
        if (o->unk0 & 2) {
            FRICTION(o, 0x40);
        }
        if (o->unk30 & 0xF) {
            switch (st) {
            case 0:
            default:
                o->unk1C = 0;
                break;
            case 1:
                o->unk1C += 0x40;
                if (o->unk1C < 0x500) {
                    o->unk1C = 0x500;
                }
                if (o->unk1C > 0x800) {
                    o->unk1C = 0x800;
                }
                break;
            case 15:
                if (D_8007F3F6 != 0 && o->unk2E < 4) {
                    o->unk2E = 4;
                }
                /* fallthrough */
            case 2:
                o->unk1C -= 0x40;
                if (o->unk1C < 0x500) {
                    o->unk1C = 0;
                }
                if (o->unk1C > 0x800) {
                    o->unk1C = 0x800;
                }
                break;
            case 3:
                o->unk1C += 0x30;
                if (o->unk1C < 0x100) {
                    o->unk1C = (o->unk1C & 0xFF) | 0x400;
                }
                if (o->unk1C >= 0x500) {
                    o->unk1C = (o->unk1C & 0xFF) | 0x100;
                }
                if ((o->unk2E & 0x1F) == 0x10) {
                    if (func_80026200(o->unk4, o->unk8, 9, 0)) {
                        func_8003AD78(0x1B);
                    }
                }
                break;
            }
        } else {
            o->unk1C = 0xF00;
        }
    } else if (st == 4) {
        if (o->unk0 & 2) {
            lim = -0x200;
            APPROACH(o, lim);
        }
        WALK_ANIM(o);
    } else if (st == 5) {
        if (o->unk0 & 2) {
            lim = 0x200;
            APPROACH(o, lim);
        }
        WALK_ANIM(o);
    } else if (st == 6) {
        if (o->unk0 & 2) {
            o->unkC = -0x200;
            o->unk10 = -0x400;
        }
        WALK_ANIM(o);
    } else if (st == 7) {
        if (o->unk0 & 2) {
            o->unkC = 0x200;
            o->unk10 = -0x400;
        }
        WALK_ANIM(o);
    } else if (st == 8) {
        if (o->unk0 & 2) {
            o->unkC = -0x200;
            o->unk10 = -0x600;
        }
        WALK_ANIM(o);
    } else if (st == 9) {
        if (o->unk0 & 2) {
            o->unkC = 0x200;
            o->unk10 = -0x600;
        }
        WALK_ANIM(o);
    } else if (st == 10) {
        if (o->unk0 & 2) {
            o->unkC = -0x100;
            o->unk10 = -0x800;
            o->unk30 |= 0x8000;
        }
        WALK_ANIM(o);
    } else if (st == 11) {
        if (o->unk0 & 2) {
            o->unkC = 0x100;
            o->unk10 = -0x800;
            o->unk30 |= 0x8000;
        }
        WALK_ANIM(o);
    } else if (st == 12) {
        if (o->unk0 & 2) {
            o->unk10 = -0x400;
        } else {
            FRICTION(o, 0x10);
        }
        if (o->unk30 & 0xF) {
            o->unk1C = 0x800;
        } else {
            o->unk1C = 0xF00;
        }
    } else if (st == 13) {
        if (o->unk0 & 2) {
            o->unk10 = -0x600;
        } else {
            FRICTION(o, 0x10);
        }
        if (o->unk30 & 0xF) {
            o->unk1C = 0x800;
        } else {
            o->unk1C = 0xF00;
        }
    } else if (st == 14) {
        if (o->unk0 & 2) {
            o->unk10 = -0x800;
            o->unk30 |= 0x8000;
        } else {
            FRICTION(o, 0x10);
        }
        if (o->unk30 & 0xF) {
            o->unk1C = 0x800;
        } else {
            o->unk1C = 0xF00;
        }
    }
    if (o->unk10 >= 0) {
        o->unk30 &= 0x7FFF;
    }
    o->unk10 = (o->unk30 & 0x8000) ? o->unk10 + 0x24 : o->unk10 + 0x48;
    if (o->unk10 > 0x600) {
        o->unk10 = 0x600;
    }
}

extern Obj D_800A4940[];    /* object pool, 16 used here */
extern unsigned short D_8008144A[];
extern short D_800A4D80[];
extern short D_8007F3F6;
short D_8007F30A;
short D_8007F30C;
/* (short x, short y); no prototype in scope here: the target's calls pass the
 * ints without the sign extension a prototype would give */
int func_8001D0F8();
void func_800275F8(Obj *o);

void func_8002CC0C(Obj *o) {
    Obj *p;
    Obj *e;
    Obj *q;
    short kind;
    short i;
    int best;
    int x, y;

    kind = o->unk2C & 0xF000;
    switch (kind) {
    case -0x1000:
        if (D_8008144A[0] == 5 || D_8008144A[0] == 6) {
            o->unk2C &= 0xFFF;
        }
        return;
    case 0:
    case 0x1000:
    case 0x2000:
        break;
    default:
        return;
    }
    if ((o->unk2C & 0xFFF) < 6) {
        if (--o->unk2E == 0) {
            o->unk2E = 0x14;
            p = func_80026428(o->unk4, o->unk8, (o->unk22 + 1) | 0x8000);
            if (p != 0) {
                func_8003AD78(0x1C);
                switch (kind) {
                case 0:
                case 0x1000:
                    if ((o->unk2C & 0xFFF) == 0) {
                        D_800A4D80[0] = p->unk2E;
                        o->unk30 = p - D_800A4940;
                    } else {
                        p->unk2E = D_800A4D80[0];
                    }
                    break;
                case 0x2000:
                    p->unk2E += 0xE0 + (o->unk2C & 0xFFF) * 0xC0;
                    o->unk30 = o - D_800A4940;
                    break;
                }
                p->unk2C = (kind | 1) | (o->unk2C << 8);
            }
            o->unk2C++;
            if ((o->unk2C & 0xFFF) < 6) {
                o->unk2E = 0x14;
            } else {
                o->unk2C |= 0xFFF;
            }
        }
    }
    if (o->unk30 < 0) {
        return;
    }
    p = &D_800A4940[o->unk30];
    if (p != o) {
        if (!(((short)p->unk0 & 0x8000) && ((p->unk22 == 6 && p->unk32 != 0) || p->unk22 == o->unk22 + 1)
              && (p->unk2C & 0xFF00) == kind && p->unk24 == 0)) {
            best = 0x1000;
            q = p;
            for (i = 0; i < 16; i++) {
                e = &D_800A4940[i];
                if (((short)e->unk0 & 0x8000) && ((e->unk22 == 6 && e->unk32 != 0) || e->unk22 == o->unk22 + 1)
                    && (e->unk2C & 0xF000) == kind && e->unk24 == 0 && (e->unk2C & 0xF00) < best) {
                    best = e->unk2C & 0xF00;
                    q = e;
                }
            }
            if (best < 0x1000) {
                q->unk2C &= 0xF0FF;
                o->unk30 = q - D_800A4940;
            }
        } else if ((o->unk2C & 0xFFF) >= 6) {
            x = p->unk4 >> 8;
            if (x >= 8 && x < D_8007F30A - 8) {
                y = p->unk8 >> 8;
                if (y >= 8 && y < D_8007F30C - 8 && !func_8001D0F8(x, y)) {
                    o->unk4 = p->unk4;
                    o->unk8 = p->unk8;
                }
            }
        }
    }
    if (D_8007F3F6 == 0) {
        if (kind >= 0x2000) {
            func_8003A7EC(D_80081430, o->unk28->unk2A);
            D_8007F3F4++;
            func_800275F8(o);
        } else {
            o->unk2E = 0xF0;
            o->unk30 = -1;
            o->unk2C = (o->unk2C + 0x1000) & 0xF000;
        }
    }
}

extern unsigned short D_800814B0;
void func_80024E18(Obj *o, short a, short b);
void *func_80024864(void *ot, short x, short y, short flags, SprDef *d, short a, short sc);

/* `pri` must be a variable: its REG_EQUIV constant is rematerialised
 * (li 0x20; sll; sra) in the join block, folded in the fallthrough one. */
void func_8002D104(Obj *o) {
    SprDef *p;
    short x, y;
    int cy;
    short pri;

    pri = 0x20;
    p = &D_80080390[o->unk28->unk2];
    x = ((o->unk4 >> 8) - D_800A4070[0]) * 60 / 64 + 0xA0;
    y = ((o->unk8 >> 8) - (cy = D_800A40F8[0] - 16)) * 60 / 64 + 0x62;
    if (o->unk24 != 0 && o->unk28->unk38 != 1) {
        if (o->unk28->unk38 != 0) {
            func_80024E18(o, o->unk28->unk38, o->unk24);
        }
        if ((unsigned short)o->unk24 >= 0x40 || (o->unk24 & 8)) {
            if (o->unk24 != -0x20) {
                func_80024468(&D_8007FC30[D_8007F364].ot[pri], x, y, o->unk0, p, 0, 0xC00);
            } else {
                func_80024864(&D_8007FC30[D_8007F364].ot[33], x, y, o->unk0, p, (short)D_800814B0 >> 5, 0xC00);
            }
        }
    } else {
        func_80024468(&D_8007FC30[D_8007F364].ot[pri], x, y, o->unk0, &p[(o->unk1C >> 8) + 1], func_80022D34(o->unkC, o->unk10), 0xC00);
    }
}

extern short D_80069658[];
short func_80023580(int vx, int vy);

void func_8002D354(Obj *o) {
    short kind;
    short sp;
    short c;
    short s;
    short d;
    Obj *pl;

    kind = o->unk2C & 0xF000;
    switch (kind) {
    case 0:
    case 0x1000:
    case 0x2000:
        if (o->unk30 == 0) {
            switch (kind) {
            case 0:
                if (o->unk2C & 0xF00) {
                    o->unk32 = D_800A4D80[o->unk2C & 0x3F];
                } else {
                    pl = (Obj *)D_80081430;
                    D_800A4D80[o->unk2C & 0x3F] = o->unk32 = func_80022D34(
                        (pl->unk4 - o->unk4) >> 8,
                        (pl->unk8 - o->unk8) >> 8);
                }
                if ((o->unk2C & 0x3F) < 0x1F) {
                    o->unk2C++;
                } else {
                    o->unk2C &= 0xFFC0;
                }
                break;
            case 0x1000:
                if (o->unk2C & 0xF00) {
                    o->unk32 = D_800A4D80[o->unk2C & 0x3F];
                } else {
                    pl = (Obj *)D_80081430;
                    D_800A4D80[o->unk2C & 0x3F] = o->unk32 = ((o->unk2E - func_80022D34(
                        (pl->unk4 - o->unk4) >> 8,
                        (pl->unk8 - o->unk8) >> 8)) & 0x200) ? 8 : -8;
                }
                if ((o->unk2C & 0x3F) < 0x1F) {
                    o->unk2C++;
                } else {
                    o->unk2C &= 0xFFC0;
                }
                break;
            case 0x2000:
                pl = (Obj *)D_80081430;
                o->unk32 = ((o->unk2E - func_80022D34(
                    (pl->unk4 - o->unk4) >> 8,
                    (pl->unk8 - o->unk8) >> 8)) & 0x200) ? 8 : -8;
                break;
            }
        }
        o->unk30 += 0xE;
        if (o->unk30 >= 0x480) {
            o->unk30 = 0;
        }
        if (o->unk30 < 0x80) {
            o->unk1C = (o->unk30 / 64) << 8;
            o->unkC = o->unkC * 15 / 16;
            o->unk10 = o->unk10 * 15 / 16;
        } else {
            if (o->unk30 < 0x8E) {
                func_8003AD78(0x20);
            }
            o->unk1C = D_80069658[(o->unk30 - 0x80) * 18 / 1024];
            if (o->unk30 < 0x1C0) {
                c = D_8006A0D8[o->unk2E & 0x3FF] * 5 / 8;
                s = D_8006A0D8[(o->unk2E - 0x100) & 0x3FF] * 5 / 8;
                o->unkC = c - (o->unkC - c) / 16;
                o->unk10 = s - (o->unk10 - s) / 16;
                switch (kind) {
                case 0:
                    if (o->unk32 != o->unk2E) {
                        d = (o->unk32 - o->unk2E) & 0x200;
                        if (d) {
                            o->unk2E -= 12;
                        } else {
                            o->unk2E += 12;
                        }
                        if ((d ^ (o->unk32 - o->unk2E)) & 0x200) {
                            o->unk2E = o->unk32;
                        }
                    }
                    break;
                case 0x1000:
                case 0x2000:
                    o->unk2E += o->unk32;
                    break;
                }
            } else {
                sp = func_80023580(o->unkC, o->unk10) - 2;
                if (sp < 0) {
                    sp = 0;
                }
                c = D_8006A0D8[o->unk2E & 0x3FF] * sp / 1024;
                s = D_8006A0D8[(o->unk2E - 0x100) & 0x3FF] * sp / 1024;
                o->unkC += (c - o->unkC) / 16;
                o->unk10 += (s - o->unk10) / 16;
                switch (kind) {
                case 0:
                    if (o->unk32 != o->unk2E) {
                        d = (o->unk32 - o->unk2E) & 0x200;
                        if (d) {
                            o->unk2E -= 12;
                        } else {
                            o->unk2E += 12;
                        }
                        if ((d ^ (o->unk32 - o->unk2E)) & 0x200) {
                            o->unk2E = o->unk32;
                        }
                    }
                    break;
                case 0x1000:
                case 0x2000:
                    o->unk2E += o->unk32 * sp / 1024;
                    break;
                }
            }
        }
        o->unk4 += o->unkC;
        o->unk8 += o->unk10;
        break;
    }
    if (func_8001D0F8(o->unk4 >> 8, o->unk8 >> 8)) {
        o->unk0 |= 0x1000;
    } else {
        o->unk0 &= ~0x1000;
    }
}

void func_8002D9EC(Obj *o) {
    SprDef *p;
    short x, y;

    p = &D_80080390[o->unk28->unk2];
    x = (o->unk4 >> 8) * 56 / 64 - D_800A4060[0] + 0xA0;
    y = (o->unk8 >> 8) * 56 / 64 - D_800A40E8[0] + 0x70;
    func_80023B98(getot(29), x, y, o->unk0, &p[(o->unk1C >> 8) + 1]);
}

void func_8002DAD8(Obj *o) {
    SprDef *p;
    short x, y;
    unsigned char *prim;
    short v;
    int cy;

    p = &D_80080390[o->unk28->unk2];
    x = ((o->unk4 >> 8) - D_800A4070[0]) * 60 / 64 + 0xA0;
    y = ((o->unk8 >> 8) - (cy = D_800A40F8[0] - 16)) * 60 / 64 + 0x62;
    prim = func_80024468(getot(32), x, y, o->unk0, &p[(o->unk1C >> 8) + 1], o->unk2E, o->unk30);
    v = 16 - (unsigned char)((unsigned short)o->unk2C >> 4);
    func_80055C84(prim, 0);
    prim[4] = v - 0x80;
    prim[5] = -0x80 - v * 2;
    prim[6] = -0x80 - v * 2;
}

typedef struct {
    unsigned short unk0;
    char pad2[0x96];
    short unk98;
    short unk9A;
    char pad9C[8];
    short unkA4;
    short unkA6[8];
    short unkB6[8];
} Rope;

extern short D_8007F350;
short func_8001D814(short x, short y);
void func_80026FB8(Obj *o, Rope *r);

void func_8002DC24(Obj *o, Rope *r) {
    int s;
    short *q;

    o->unk1C += 0x40;
    if (o->unk1C >= 0x600) {
        o->unk1C &= 0xFF;
    }
    o->unk2E = D_8006A0D8[(D_8007F350 << 3) & 0x3F8] / 16;
    s = r->unk98 - r->unk9A;
    if (r->unk0 & 2) {
        s >>= 2;
    }
    s -= 8;
    if (s < 0) {
        s = 0;
    }
    o->unk30 += s * 4 - 4;
    if (o->unk30 < 0x1000) {
        o->unk30 = 0x1000;
    }
    if (o->unk30 >= 0x1800) {
        o->unk30 = 0x1800;
    }
    s = D_8006A0D8[(D_8007F350 << 3) & 0x3F8] / 16;
    if (func_8001D814(o->unk4 >> 8, (o->unk8 >> 8) - 0x30)) {
        s += 16;
    }
    if (func_8001D814(o->unk4 >> 8, (o->unk8 >> 8) + 0x30)) {
        s -= 16;
    }
    if (o->unk10 >= s) {
        o->unk10 -= 16;
        if (o->unk10 < s) {
            o->unk10 = s;
        }
    } else {
        o->unk10 += 16;
        if (o->unk10 >= s) {
            o->unk10 = s;
        }
    }
    if (o->unkC >= 0) {
        o->unkC -= 16;
        if (o->unkC < 0) {
            o->unkC = 0;
        }
    } else {
        o->unkC += 16;
        if (o->unkC >= 0) {
            o->unkC = 0;
        }
    }
    func_80026FB8(o, r);
    q = r->unkA4 != 1 ? r->unkB6 : r->unkA6;
    o->unk32 = func_80022D34(q[0] - q[8], q[1] - q[9]);
    o->unk2C |= 0x4000;
}

short func_8002DE8C(Obj *o) {
    short a;

    func_8003AD78(0x22);
    if ((o->unk2C & 0x3F0) == 0) {
        return 0;
    }
    o->unk2C -= 0x10;
    if ((o->unk2C & 0x3F0) != 0) {
        return 0;
    }
    func_8003A7EC(D_80081430, o->unk28->unk2A);
    o->unk32 = 0xB4;
    D_8007F3F4++;
    o->unk2C |= 0xF;
    a = func_80022D34(o->unkC, o->unk10);
    o->unkC = D_8006A0D8[a & 0x3FF] * 2;
    o->unk10 = D_8006A0D8[(a - 0x100) & 0x3FF] * 2;
    func_8003AD78(0x21);
    o->unk0 |= 0x3000;
    return 1;
}

void func_8002DF84(Obj *o) {
    short f;
    int r;
    short s;

    if (o->unk2C & 0x4000) {
        s = o->unk30 >> 3;
        if (s >= 0x220) {
            o->unkC = D_8006A0D8[o->unk32 & 0x3FF] * s >> 8;
            o->unk10 = D_8006A0D8[(o->unk32 - 0x100) & 0x3FF] * s >> 8;
            func_8003AD78(0x21);
            o->unk32 = 0xB4;
            o->unk2C = (o->unk2C & 0xBFF0) | 4;
        } else {
            o->unk24 = 0;
            if (!(o->unk0 & 0x80)) {
                o->unk28->unk8(o);
            }
            o->unk32 = -1;
            o->unk2C &= 0xBFF0;
        }
    }
    o->unk30 -= 8;
    if (o->unk30 < 0x400) {
        o->unk30 = 0x400;
        if (o->unk24 >= 5) {
            o->unk24 -= 2;
        }
    }
    o->unkC = o->unkC * 127 / 128;
    o->unk10 = o->unk10 * 127 / 128;
    r = func_8001AD60(o);
    if (r & 1) {
        func_80027640(o);
        return;
    }
    f = 0;
    if ((o->unk8 < -0x1000 && o->unk10 < 0) || ((D_8007F41C << 8) < o->unk8 && o->unk10 > 0)) {
        f = 1;
        o->unk10 = -o->unk10;
    } else if (r & 0xC000) {
        f = 1;
        o->unk10 = -o->unk10;
    }
    if (r & 0x3000) {
        f = 1;
        o->unkC = -o->unkC;
    }
    if (f) {
        if (o->unkC >= -0x40 && o->unkC < 0x40) {
            if (o->unkC < 0) {
                o->unk0 ^= 1;
            } else {
                o->unk0 &= ~1;
            }
        }
        if (func_8002DE8C(o)) {
            o->unk24 = 0;
        }
    }
}

int func_8001D720(Obj *o);

#define TOWARD(v, t, d)                                     \
    if ((v) >= (t)) {                                       \
        (v) -= (d);                                         \
        if ((v) < (t)) {                                    \
            (v) = (t);                                      \
        }                                                   \
    } else {                                                \
        (v) += (d);                                         \
        if ((v) >= (t)) {                                   \
            (v) = (t);                                      \
        }                                                   \
    }

#define TOWARD0(v, d)                                       \
    if ((v) >= 0) {                                         \
        (v) -= (d);                                         \
        if ((v) < 0) {                                      \
            (v) = 0;                                        \
        }                                                   \
    } else {                                                \
        (v) += (d);                                         \
        if ((v) >= 0) {                                     \
            (v) = 0;                                        \
        }                                                   \
    }

#define TURN0(o, d)                                         \
    if ((o)->unk2E != 0) {                                  \
        if ((o)->unk2E & 0x200) {                           \
            (o)->unk2E += (d);                              \
            if (!((o)->unk2E & 0x200)) {                    \
                (o)->unk2E = 0;                             \
            }                                               \
        } else {                                            \
            (o)->unk2E -= (d);                              \
            if ((o)->unk2E & 0x200) {                       \
                (o)->unk2E = 0;                             \
            }                                               \
        }                                                   \
    }

#define SCALE1000(o)                                        \
    if ((o)->unk30 != 0) {                                  \
        if ((o)->unk30 >= 0x1000) {                         \
            (o)->unk30 -= 8;                                \
            if ((o)->unk30 < 0x1000) {                      \
                (o)->unk30 = 0x1000;                        \
            }                                               \
        } else {                                            \
            (o)->unk30 += 8;                                \
            if ((o)->unk30 >= 0x1000) {                     \
                (o)->unk30 = 0x1000;                        \
            }                                               \
        }                                                   \
    }

#define BOB(o, s)                                           \
    s = D_8006A0D8[(D_8007F350 << 3) & 0x3F8] / 16;         \
    if (func_8001D814((o)->unk4 >> 8, ((o)->unk8 >> 8) - 0x30)) { \
        s += 16;                                            \
    }                                                       \
    if (func_8001D814((o)->unk4 >> 8, ((o)->unk8 >> 8) + 0x30)) { \
        s -= 16;                                            \
    }

int func_8002E224(Obj *o) {
    int s;
    int r;
    int v;
    int w;
    short a;
    short t;
    Obj *pl;

    if ((o->unk2C & 0xF) == 0xF) {
        o->unk2E = a = o->unk2E + 0x40;
        o->unkC -= D_8006A0D8[a & 0x3FF] >> 4;
        o->unk10 -= D_8006A0D8[(a - 0x100) & 0x3FF] >> 4;
        o->unk30 = o->unk30 * 63 / 64;
        if (o->unk30 <= 0x100) {
            o->unk30 = 0x100;
        }
        if (--o->unk32 < 0) {
            return 1;
        }
        o->unk4 += o->unkC;
        o->unk8 += o->unk10;
        return 0;
    }
    switch (o->unk2C & 0xF) {
    case 0:
        o->unk1C += 0x40;
        if (o->unk1C >= 0x600) {
            o->unk1C &= 0xFF;
        }
        TURN0(o, 4);
        SCALE1000(o);
        BOB(o, s);
        TOWARD(o->unk10, s, 16);
        s = 0x80;
        if (o->unk0 & 1) {
            s = -0x80;
        }
        TOWARD(o->unkC, s, 16);
        r = func_8001D720(o);
        if (r & 1) {
            return 1;
        }
        if (r & 0x3000) {
            o->unkC = 0;
        }
        if (o->unk0 & 1) {
            if (func_8001D814((o->unk4 >> 8) - 0x40, o->unk8 >> 8)) {
                r |= 0x2000;
            }
        } else {
            if (func_8001D814((o->unk4 >> 8) + 0x40, o->unk8 >> 8)) {
                r |= 0x1000;
            }
        }
        if (o->unk32 != 0) {
            o->unk32--;
        }
        if (!(r & 0x3000)) {
            return 0;
        }
        if (o->unk32 != 0) {
            o->unk32 = 0;
            o->unk0 ^= 1;
        } else {
            r = func_80027884();
            o->unk32 = 0x3C;
            o->unk2C = (o->unk2C & 0xDFF0) | (w = (r & 0x2000) | 1);
        }
        break;
    case 1:
        o->unk1C += 0x40;
        if (o->unk1C >= 0x600) {
            o->unk1C &= 0xFF;
        }
        TURN0(o, 4);
        SCALE1000(o);
        BOB(o, s);
        TOWARD(o->unk10, s, 16);
        v = o->unk10;
        if (v >= s) {
            o->unk10 = v - 4;
            if (o->unk10 < s) {
                o->unk10 = s;
            }
        } else {
            o->unk10 = v + 4;
            if (o->unk10 >= s) {
                o->unk10 = s;
            }
        }
        if (func_8001D720(o) & 1) {
            return 1;
        }
        if (--o->unk32 < 0) {
            o->unk32 = 0x168;
            o->unk2C++;
        }
        break;
    case 2:
        o->unk1C += 0x40;
        if (o->unk1C >= 0x600) {
            o->unk1C &= 0xFF;
        }
        TURN0(o, 4);
        SCALE1000(o);
        s = -0x80;
        if (o->unk2C & 0x2000) {
            s = 0x80;
        }
        TOWARD(o->unk10, s, 4);
        TOWARD0(o->unkC, 8);
        r = func_8001D720(o);
        if (r & 1) {
            return 1;
        }
        if (r & 0x3000) {
            o->unkC = 0;
        }
        if (o->unk2C & 0x2000) {
            if ((D_8007F41C << 8) < o->unk8 || func_8001D814(o->unk4 >> 8, (o->unk8 >> 8) + 0x30) || (r & 0x8000)) {
                o->unk2C &= ~0x2000;
            }
        } else {
            if (o->unk8 < -0x1000 || func_8001D814(o->unk4 >> 8, (o->unk8 >> 8) - 0x30) || (r & 0x4000)) {
                o->unk2C |= 0x2000;
            }
        }
        if (--o->unk32 < 0) {
            o->unk32 = 0x3C;
            o->unk2C &= 0xFFF0;
        }
        break;
    case 4:
        o->unk1C += 0x80;
        if (o->unk1C >= 0x600) {
            o->unk1C &= 0xFF;
        }
        if (o->unk32 > 0x3C) {
            TURN0(o, 6);
            SCALE1000(o);
        } else {
            pl = (Obj *)D_80081430;
            a = func_80022D34((pl->unk4 - o->unk4) >> 8, (pl->unk8 - o->unk8) >> 8);
            if (o->unk32 == 0x3C) {
                int f = ((short)o->unk0 & 0xFFFE) | ((unsigned short)a >> 9 & 1);
                o->unk0 = f;
            }
            a = a + ((o->unk0 & 1) ? 0x100 : -0x100);
            if (o->unk2E != a) {
                if ((o->unk2E - a) & 0x200) {
                    o->unk2E += 8;
                    if (!((o->unk2E - a) & 0x200)) {
                        o->unk2E = a;
                    }
                } else {
                    o->unk2E -= 8;
                    if ((o->unk2E - a) & 0x200) {
                        o->unk2E = a;
                    }
                }
            }
        }
        BOB(o, s);
        TOWARD(o->unk10, s, 16);
        TOWARD0(o->unkC, 8);
        if (func_8001D720(o) & 1) {
            return 1;
        }
        if (--o->unk32 != 0) {
            return 0;
        }
        o->unk32 = 0xF0;
        o->unk2C++;
        a = o->unk2E + ((o->unk0 & 1) ? -0x100 : 0x100);
        o->unkC = D_8006A0D8[a & 0x3FF] * 2;
        o->unk10 = D_8006A0D8[(a - 0x100) & 0x3FF] * 2;
        break;
    case 5:
        o->unk1C += 0x80;
        if (o->unk1C >= 0x600) {
            o->unk1C &= 0xFF;
        }
        if (o->unk32 >= 0x3C) {
            o->unkC = o->unkC * 127 / 128;
            o->unk10 = o->unk10 * 127 / 128;
        } else {
            TURN0(o, 6);
            SCALE1000(o);
            o->unkC = o->unkC * 7 / 8;
            o->unk10 = o->unk10 * 7 / 8;
        }
        r = func_8001AD60(o);
        if (r & 1) {
            return 1;
        }
        a = 0;
        if ((o->unk8 < -0x1000 && o->unk10 < 0) || ((D_8007F41C << 8) < o->unk8 && o->unk10 > 0)) {
            a = 1;
            o->unk10 = -o->unk10;
        } else if (r & 0xC000) {
            a = 1;
            o->unk10 = -o->unk10;
        }
        if (r & 0x3000) {
            a = 1;
            o->unkC = -o->unkC;
        }
        if (a) {
            if (o->unk32 > 0x3C) {
                o->unk32 = 0x3C;
                if (func_8002DE8C(o)) {
                    return 0;
                }
            }
        }
        if (--o->unk32 != 0) {
            return 0;
        }
        o->unk32 = -1;
        o->unk2C &= 0xFFF0;
        break;
    }
    return 0;
}

int func_8002F11C(Obj *o, short a1) {
    if (a1 == 0) {
        func_80026A04((short)(o->unk22 + 1));
        o->unk2E = 0x5A;
        o->unk8 -= 0x4000;
    }
    return 0;
}

void func_8002F174(Obj *o) {
    func_8002AE64(o, 0);
}

void func_8002F194(Obj *o) {
    func_8002AE64(o, 1);
}

int func_8002F1B4(Obj *o) {
    short v = (func_80027884() & 0xFF) + 0x10;
    int r;

    if (o->unk0 & 1) {
        r = -v;
    } else {
        r = v;
    }
    o->unkC = r;
    o->unk2C = 0x8014;
    return 0;
}
