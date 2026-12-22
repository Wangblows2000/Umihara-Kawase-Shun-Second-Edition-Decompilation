/* Pictures for the display of the VMU, made from the disc by tools/vmu_art.py. A row is 64 bits; the highest bit is
   the left pixel, 1 = black. */
#ifndef DREAMCAST_VMU_ART_H
#define DREAMCAST_VMU_ART_H

#include <stdint.h>

#define VMU_DIGIT_HEIGHT 16
#define VMU_ICON_HEIGHT 14
#define VMU_FISH_FRAMES 6
#define VMU_FISH_HEIGHT 32

extern const uint64_t kVmuDigits[10][VMU_DIGIT_HEIGHT]; /* 12 pixels wide */
extern const uint64_t kVmuIcon[1][VMU_ICON_HEIGHT];     /* 18 pixels wide */
extern const int kVmuFishWidth;
extern const uint64_t kVmuFish[VMU_FISH_FRAMES][VMU_FISH_HEIGHT];

#endif /* DREAMCAST_VMU_ART_H */
