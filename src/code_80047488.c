#include "common.h"

short func_8003D768(void);
short func_8003D4D8(void);
short func_8003D238(void);
short func_8004CD08(void);
short func_8003C6A4(void);
short func_8003CB48();
extern unsigned char D_800B75B0[];
extern unsigned char D_800B75A0[];
extern unsigned char D_8006B9F4[][14];
extern unsigned char D_8006B9BC[][14];
short D_8007F5BC;
short D_8007F5C6;
short D_8007F5CA;
extern unsigned char D_8006BA50[][14];
extern unsigned char D_8006BA60[][14];
extern unsigned char D_8006BAC4[][14];
extern unsigned char D_8006BAE0[][14];
extern unsigned char D_8006BB18[][14];
extern unsigned char D_8006BB34[][14];
extern unsigned char D_8006BA2C[][10];
extern unsigned char D_8006BA70[][10];
extern unsigned char D_8006BA38[][12];
extern unsigned char D_8006BA94[][12];
extern unsigned char D_8006BA7C[][12];
extern unsigned char D_8006BAAC[][12];
extern unsigned char D_8006BB0C[][12];
extern unsigned char D_8006BB50[][10];
extern unsigned char D_8006BB64[][10];
unsigned char D_8007F2FC[1][6];
extern unsigned char D_8006BB78[10];
short D_8007F5A2;
void func_8004C5B0(unsigned short *dst, short w, short h, int pal);

void func_8004C6D8();
extern unsigned char D_8006B9B0[];
extern unsigned char D_8006B6F8[][14];
short D_8007F5BA;
short D_8007F5BE;
short D_8007F5C0;
short D_8007F5C2;
short D_8007F59E;

void func_80047488(short n, unsigned short *dst) {
    short name[12];
    short buf[8][16];
    short i, j;
    short v;
    short r;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = 0;
        }
    }
    func_8004C5B0(&buf[0][0], 16, 8, 1);
    func_8004C6D8(D_8006B9B0, &buf[0][1]);
    for (i = 0; i != 9; i++) {
        if (D_800B75B0[i] != 0) {
            name[i] = D_800B75B0[i] | 0x100;
        } else {
            name[i] = 0;
        }
    }
    if (D_8007F5BA == 0) {
        if ((D_8007F5C0 == 13) & (D_8007F5C2 == 0) & (D_8007F59E == 0)) {
            if (D_8007F5A2 & 8) {
                func_8004C6D8(name, &buf[1][2]);
            }
        } else {
            func_8004C6D8(name, &buf[1][2]);
            if (D_8007F5A2 & 8) {
                buf[1][D_8007F5BE + 2] = 0x5CE;
            }
        }
    } else {
        func_8004C6D8(name, &buf[1][2]);
    }
    v = D_8007F5CA;
    r = v % 100;
    buf[1][13] = r % 10 + 0x510;
    if (v >= 10) {
        buf[1][12] = r / 10 + 0x510;
    }
    if (v >= 100) {
        buf[1][11] = v / 100 + 0x510;
    }
    if (D_8007F5C6 == 0) {
        buf[1][14] = (D_8007F5BC + 0xD0) | 0x100;
    }
    if (D_8007F5C6 == 1) {
        buf[1][14] = (D_8007F5BC + 0xD0) | 0x200;
    }
    if (D_8007F5C6 == 2) {
        buf[1][14] = (D_8007F5BC + 0xD0) | 0x300;
    }
    for (i = 0; i != 5; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 2][j + 1] = D_8006B6F8[i + D_8007F59E][j] + 0x100;
        }
    }
    if (D_8007F5A2 & 8) {
        buf[D_8007F5C2 + 2][D_8007F5C0 + 1] = 0x5CE;
    }
    if (D_8007F59E > 0) {
        buf[1][1] = 0x1C8;
    }
    if (D_8007F59E + 5 < 8) {
        buf[7][1] = 0x1C9;
    }
    for (i = 0; i != 8 - n; i++) {
        for (j = 0; j != 16; j++) {
            *dst++ = buf[i][j];
        }
    }
}

void func_800478B8(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;
    short v;
    short r;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 4; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 2][j + 1] = D_8006B9BC[i][j] | 0x100;
        }
    }
    for (i = 0; i != 8; i++) {
        if (D_800B75B0[i] == 0) {
            break;
        }
        buf[2][i + 2] = D_800B75B0[i] | 0x100;
    }
    v = D_8007F5CA;
    r = v % 100;
    buf[5][4] = 0x5D5;
    buf[2][13] = r % 10 + 0x510;
    if (v >= 10) {
        buf[2][12] = r / 10 + 0x510;
    }
    if (v >= 100) {
        buf[2][11] = v / 100 + 0x510;
    }
    if (D_8007F5C6 == 0) {
        buf[2][14] = (D_8007F5BC + 0xD0) | 0x100;
    }
    if (D_8007F5C6 == 1) {
        buf[2][14] = (D_8007F5BC + 0xD0) | 0x200;
    }
    if (D_8007F5C6 == 2) {
        buf[2][14] = (D_8007F5BC + 0xD0) | 0x300;
    }
    func_8004C5B0(&buf[1][n], (8 - n) * 2, 6, 5);
    if (D_8007F5A2 & 8) {
        buf[6][14] = 0x5C9;
    }
    dst += n + 16;
    for (i = 1; i != 7; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

void func_80047C40(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i < 0x80; i++) {
        ((short *)buf)[i] = -1;
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 16; j++) {
            buf[i + 2][j + 1] = D_8006B9F4[i][j] | 0x100;
        }
    }
    buf[5][4] = 0x5D5;
    for (i = 0; i < 8; i++) {
        if (D_800B75A0[i] == 0) {
            break;
        }
        buf[2][i + 2] = D_800B75A0[i] | 0x100;
    }
    for (i = 0; i < 8; i++) {
        if (D_800B75B0[i] == 0) {
            break;
        }
        buf[3][i + 2] = D_800B75B0[i] | 0x100;
    }
    func_8004C5B0(&buf[1][n], (8 - n) * 2, 6, 5);
    if (D_8007F5A2 & 8) {
        buf[6][14] = 0x5C9;
    }
    dst += n + 16;
    for (i = 1; i != 7; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

int func_80047EFC(short arg) {
    short r;

    while (1) {
        switch (func_8003D768()) {
        case 0:
            switch (func_8003CB48(&D_800B75B0, arg)) {
            case 0:
                func_8004C9CC();
                return 0;
            case 1:
                func_8004CCAC();
                return -1;
            default:
                func_8004CA84();
                return -1;
            }
        case 1:
            func_8004CBF4();
            return -1;
        case 2:
            func_8004CC50();
            return -1;
        case 4:
            r = func_8004CD08();
            if (r == -1) {
                return -1;
            }
            if (r != 0) {
                break;
            }
            if (func_8003C6A4() == 0) {
                func_8004CD88();
                break;
            }
            func_8004CDE0();
            return -1;
        }
    }
}

int func_80048044(void) {
    while (1) {
        switch (func_8003D768()) {
        case 0:
            switch (func_8003D4D8()) {
            case 0:
                func_8004CA28();
                return 0;
            case 3:
                func_8004CB3C();
                return -1;
            case 4:
                func_8004CB98();
                return -1;
            default:
                func_8004CAE0();
                return -1;
            }
        case 1:
            func_8004CBF4();
            return -1;
        case 2:
            func_8004CC50();
            return -1;
        case 4:
            func_8004CE3C();
            return -1;
        }
    }
}

int func_80048160(void) {
    short r;

    while (1) {
        switch (func_8003D768()) {
        case 0:
            switch (func_8003D238()) {
            case 0:
                func_8004C9CC();
                return 0;
            case 1:
                func_8004CCAC();
                return -1;
            default:
                func_8004CA84();
                return -1;
            }
        case 1:
            func_8004CBF4();
            return -1;
        case 2:
            func_8004CC50();
            return -1;
        case 4:
            r = func_8004CD08();
            if (r == -1) {
                return -1;
            }
            if (r != 0) {
                break;
            }
            if (func_8003C6A4() == 0) {
                func_8004CD88();
                break;
            }
            func_8004CDE0();
            return -1;
        }
    }
}

void func_80048294(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 1; i++) {
        for (j = 0; j != 10; j++) {
            buf[i + 4][j + 3] = D_8006BA2C[i][j] | 0x100;
        }
    }
    func_8004C5B0(&buf[3][n + 2], (6 - n) * 2, 3, 5);
    if (D_8007F5A2 & 8) {
        buf[5][12] = 0x5C9;
    }
    dst += n + 2 + 48;
    for (i = 3; i != 6; i++) {
        for (j = n + 2; j != (6 - n) * 2 + n + 2; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (6 - n) * 2 - 16;
    }
}

void func_800484D0(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 12; j++) {
            buf[i + 4][j + 2] = D_8006BA38[i][j] | 0x100;
        }
    }
    func_8004C5B0(&buf[3][n + 1], (7 - n) * 2, 4, 5);
    if (D_8007F5A2 & 8) {
        buf[6][13] = 0x5C9;
    }
    dst += n + 1 + 48;
    for (i = 3; i != 7; i++) {
        for (j = n + 1; j != (7 - n) * 2 + n + 1; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (7 - n) * 2 - 16;
    }
}

void func_8004870C(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 1; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 4][j + 1] = D_8006BA50[i][j] | 0x100;
        }
    }
    func_8004C5B0(&buf[3][n], (8 - n) * 2, 3, 5);
    if (D_8007F5A2 & 8) {
        buf[5][14] = 0x5C9;
    }
    dst += n + 48;
    for (i = 3; i != 6; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

void func_80048938(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 1; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 4][j + 1] = D_8006BA60[i][j] | 0x100;
        }
    }
    func_8004C5B0(&buf[3][n], (8 - n) * 2, 3, 5);
    if (D_8007F5A2 & 8) {
        buf[5][14] = 0x5C9;
    }
    dst += n + 48;
    for (i = 3; i != 6; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

void func_80048B64(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 1; i++) {
        for (j = 0; j != 10; j++) {
            buf[i + 4][j + 3] = D_8006BA70[i][j] | 0x100;
        }
    }
    func_8004C5B0(&buf[3][n + 2], (6 - n) * 2, 3, 5);
    if (D_8007F5A2 & 8) {
        buf[5][12] = 0x5C9;
    }
    dst += n + 2 + 48;
    for (i = 3; i != 6; i++) {
        for (j = n + 2; j != (6 - n) * 2 + n + 2; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (6 - n) * 2 - 16;
    }
}

void func_80048DA0(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 12; j++) {
            buf[i + 3][j + 2] = D_8006BA7C[i][j] | 0x100;
        }
    }
    func_8004C5B0(&buf[2][n + 1], (7 - n) * 2, 4, 5);
    if (D_8007F5A2 & 8) {
        buf[5][13] = 0x5C9;
    }
    dst += n + 1 + 32;
    for (i = 2; i != 6; i++) {
        for (j = n + 1; j != (7 - n) * 2 + n + 1; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (7 - n) * 2 - 16;
    }
}

void func_80048FDC(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 12; j++) {
            buf[i + 4][j + 2] = D_8006BA94[i][j] | 0x100;
        }
    }
    func_8004C5B0(&buf[3][n + 1], (7 - n) * 2, 4, 5);
    if (D_8007F5A2 & 8) {
        buf[6][13] = 0x5C9;
    }
    dst += n + 1 + 48;
    for (i = 3; i != 7; i++) {
        for (j = n + 1; j != (7 - n) * 2 + n + 1; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (7 - n) * 2 - 16;
    }
}

void func_80049218(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 12; j++) {
            buf[i + 3][j + 2] = D_8006BAAC[i][j] | 0x100;
        }
    }
    func_8004C5B0(&buf[2][n + 1], (7 - n) * 2, 4, 5);
    if (D_8007F5A2 & 8) {
        buf[5][13] = 0x5C9;
    }
    dst += n + 1 + 32;
    for (i = 2; i != 6; i++) {
        for (j = n + 1; j != (7 - n) * 2 + n + 1; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (7 - n) * 2 - 16;
    }
}

void func_80049454(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 4][j + 1] = D_8006BAC4[i][j] | 0x100;
        }
    }
    func_8004C5B0(&buf[3][n], (8 - n) * 2, 4, 5);
    if (D_8007F5A2 & 8) {
        buf[6][14] = 0x5C9;
    }
    dst += n + 48;
    for (i = 3; i != 7; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

void func_80049680(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 3; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 3][j + 1] = D_8006BAE0[i][j] | 0x100;
        }
    }
    buf[5][5] = 0x5D5;
    func_8004C5B0(&buf[2][n], (8 - n) * 2, 5, 2);
    if (D_8007F5A2 & 8) {
        buf[6][14] = 0x2C9;
    }
    dst += n + 32;
    for (i = 2; i != 7; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

void func_800498B4(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 1; i++) {
        for (j = 0; j != 12; j++) {
            buf[i + 4][j + 2] = D_8006BB0C[i][j] | 0x100;
        }
    }
    func_8004C5B0(&buf[3][n + 1], (7 - n) * 2, 3, 5);
    if (D_8007F5A2 & 8) {
        buf[7][13] = 0x5C9;
    }
    dst += n + 1 + 48;
    for (i = 3; i != 6; i++) {
        for (j = n + 1; j != (7 - n) * 2 + n + 1; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (7 - n) * 2 - 16;
    }
}

void func_80049AF0(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 3][j + 1] = D_8006BB18[i][j] | 0x100;
        }
    }
    func_8004C5B0(&buf[2][n], (8 - n) * 2, 4, 5);
    if (D_8007F5A2 & 8) {
        buf[5][14] = 0x5C9;
    }
    dst += n + 32;
    for (i = 2; i != 6; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

void func_80049D1C(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 4][j + 1] = D_8006BB34[i][j] | 0x100;
        }
    }
    func_8004C5B0(&buf[3][n], (8 - n) * 2, 3, 5);
    if (D_8007F5A2 & 8) {
        buf[5][14] = 0x5C9;
    }
    dst += n + 48;
    for (i = 3; i != 6; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}

void func_80049F48(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 10; j++) {
            buf[i + 3][j + 4] = D_8006BB50[i][j] | 0x100;
        }
    }
    func_8004C5B0(&buf[2][n + 3], (6 - n) * 2, 4, 2);
    if (D_8007F5A2 & 8) {
        buf[5][13] = 0x2C9;
    }
    dst += n + 3 + 32;
    for (i = 2; i != 6; i++) {
        for (j = n + 3; j != (6 - n) * 2 + n + 3; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (6 - n) * 2 - 16;
    }
}

void func_8004A184(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 1; i++) {
        for (j = 0; j != 6; j++) {
            buf[i + 4][j + 5] = D_8007F2FC[i][j] | 0x100;
        }
    }
    func_8004C5B0(&buf[3][n + 4], (4 - n) * 2, 3, 5);
    if (D_8007F5A2 & 8) {
        buf[5][10] = 0x5C9;
    }
    dst += n + 4 + 48;
    for (i = 3; i != 6; i++) {
        for (j = n + 4; j != (4 - n) * 2 + n + 4; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (4 - n) * 2 - 16;
    }
}

void func_8004A3BC(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 2; i++) {
        for (j = 0; j != 10; j++) {
            buf[i + 3][j + 4] = D_8006BB64[i][j] | 0x100;
        }
    }
    func_8004C5B0(&buf[2][n + 3], (6 - n) * 2, 4, 2);
    if (D_8007F5A2 & 8) {
        buf[5][13] = 0x2C9;
    }
    dst += n + 3 + 32;
    for (i = 2; i != 6; i++) {
        for (j = n + 3; j != (6 - n) * 2 + n + 3; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (6 - n) * 2 - 16;
    }
}

void func_8004A5F8(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;

    for (i = 0; i < 0x80; i++) {
        ((short *)buf)[i] = -1;
    }
    for (i = 0; i < 10; i++) {
        buf[4][i + 3] = D_8006BB78[i] | 0x100;
    }
    func_8004C5B0(&buf[3][n + 2], (6 - n) * 2, 3, 5);
    if (D_8007F5A2 & 8) {
        buf[5][12] = 0x5C9;
    }
    dst += n + 2 + 48;
    for (i = 3; i != 6; i++) {
        for (j = n + 2; j != (6 - n) * 2 + n + 2; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (6 - n) * 2 - 16;
    }
}

typedef struct {
    short unk0, unk2, unk4, unk6;
    unsigned char unk8[8];
} Unk800B5190;
typedef struct {
    short num;
    unsigned char b2;
    unsigned char pad3[0x25];
} StageInfo;
Unk800B5190 *func_8003D72C(short i);
extern unsigned char D_8006BB84[][14];
extern unsigned char D_8006BBB0[];
extern StageInfo D_800696D8[];
short D_8007F59C;
short D_8007F5CC;

void func_8004A7C8(short n, unsigned short *dst) {
    short buf[8][16];
    short i, j;
    Unk800B5190 *p;

    for (i = 0; i != 8; i++) {
        for (j = 0; j != 16; j++) {
            buf[i][j] = -1;
        }
    }
    for (i = 0; i != 3; i++) {
        for (j = 0; j != 14; j++) {
            buf[i + 3][j + 1] = D_8006BB84[i][j] | 0x100;
        }
    }
    for (i = 0; i != 5; i++) {
        buf[3][i + 8] = D_8006BBB0[i] | 0x500;
    }
    buf[5][4] = 0x5D5;
    p = func_8003D72C(D_8007F59C);
    for (i = 0; i != 8; i++) {
        buf[2][i + 2] = p->unk8[i] | 0x100;
    }
    if (D_8007F5CC == 0) {
        buf[2][13] = (D_800696D8[p->unk0].num % 10 + 0x10) | 0x500;
        if (D_800696D8[p->unk0].num >= 10) {
            buf[2][12] = (D_800696D8[p->unk0].num / 10 + 0x10) | 0x500;
        }
    } else {
        buf[2][13] = (p->unk6 % 10 + 0x10) | 0x500;
        if (p->unk6 >= 10) {
            buf[2][12] = (p->unk6 / 10 + 0x10) | 0x500;
        }
    }
    if (p->unk4 == 0) {
        buf[2][14] = (D_800696D8[p->unk0].b2 + 0xD0) | 0x100;
    }
    if (p->unk4 == 1) {
        buf[2][14] = (D_800696D8[p->unk0].b2 + 0xD0) | 0x200;
    }
    if (p->unk4 == 2) {
        buf[2][14] = (D_800696D8[p->unk0].b2 + 0xD0) | 0x300;
    }
    func_8004C5B0(&buf[1][n], (8 - n) * 2, 6, 2);
    if (D_8007F5A2 & 8) {
        buf[6][14] = 0x2C9;
    }
    dst += n + 16;
    for (i = 1; i != 7; i++) {
        for (j = n; j != (8 - n) * 2 + n; j++) {
            *dst++ = buf[i][j];
        }
        dst -= (8 - n) * 2 - 16;
    }
}
