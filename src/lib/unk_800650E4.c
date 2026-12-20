#include "snd_int.h"

typedef struct {
    short unk0;
    short unk2;
    short unk4;
    char pad6[0x1D - 0x6];
    u_char unk1D;
    char pad1E[0x38 - 0x1E];
} SVM_VOICE;
extern SVM_VOICE D_800BC110[];

void func_800650E4(u_char voice)
{
    D_800BC110[voice].unk1D = 0;
    D_800BC110[voice].unk0 = 0;
    D_800BC110[voice].unk4 = 0;
}
