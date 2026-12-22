/* Textures: loading of the font, the stage textures (TIM archives) and the sprite sets, and the allocation of
   areas and palettes in VRAM for the sprites. */

#include "common.h"
#include "psyq/libgpu.h"
#include "game/file.h"
#include "game/main.h"
#include "game/sprite.h"
#include "game/stage.h"
#include "game/util.h"

/* Defined here: reached through $gp */
short gFontTPage;
u_short gFontClut;
short gWallPatternMode;
short gSpriteDefCount;
RECT *gVramRects;
short gVramRectCount;
short gVramSearchMode;
u_short gVramSearchWidth;
u_short gVramSearchHeight;
RECT gClutAllocRect;
short kVramPixelShift[4];
short kPixelsPerVramUnit[4];

/* A TIM file: magic number, flags (bit 3: has palettes), then the palettes and the pixels as blocks with a header of
   12 bytes: size of the block (int), x, y, w, h (short). `block` below points to such a header. */

/* Loads the font (palettes at (0, 0x1E0), picture at (0x140, 0)) and sets gFontTPage and gFontClut. Also clears the
   records of all stages. */
void FontLoad(void) {
    int *file;
    int *tim;
    u_short *block;
    RECT rect;
    short i;

    gFontTPage = GetTPage(0, 0, FONT_X, 0);
    gFontClut = GetClut(0, FONT_CLUT_Y);
    file = FileLoad("\\U3FONT.BIN;1", NULL);
    tim = DataUnpack(file, NULL);
    FileRelease(file);
    block = (u_short *)(tim + 2);
    rect.x = 0;
    rect.y = FONT_CLUT_Y;
    rect.w = 0x80;
    rect.h = 1;
    LoadImage(&rect, tim + 5);
    block += tim[2] / 2;
    rect.x = FONT_X;
    rect.y = 0;
    rect.w = block[4];
    rect.h = block[5];
    LoadImage(&rect, block + 6);
    DrawSync(0);
    DataUnpackFree(tim);
    for (i = 0; i < STAGE_COUNT; i++) {
        gStageDefs[i].clearedExits = 0;
        gStageDefs[i].reserved1C = 0;
        gStageDefs[i].reserved18 = 0;
        gStageDefs[i].bestMinutes = 0;
        gStageDefs[i].bestSeconds = 0;
        gStageDefs[i].bestFrames = 0;
    }
}

/* the strings that kBackgroundFileNames points to */
const char kBackgroundFileNameText[4][12] = { "\\BG3.BIN;1", "\\BG2.BIN;1", "\\BG1.BIN;1", "\\BG0.BIN;1" };

/* Loads an archive of packed TIM files (it starts with their offsets) and puts those in the list into VRAM. */
void TimArchiveLoad(char *name, TimPlacement *list) {
    int *file;
    int *tim;
    u_short *block;
    RECT rect;
    short i;

    file = FileLoad(name, NULL);
    for (i = 0; list[i].index >= 0; i++) {
        tim = DataUnpack((char *)file + file[list[i].index], NULL);
        block = (u_short *)(tim + 2);
        if (((u_short *)tim)[2] & TIM_HAS_CLUT) {
            rect.x = list[i].clutX;
            rect.y = list[i].clutY;
            rect.w = block[4];
            rect.h = block[5];
            LoadImage(&rect, tim + 5);
            block += tim[2] / 2;
        }
        rect.x = list[i].x;
        rect.y = list[i].y;
        rect.w = block[4];
        rect.h = block[5];
        LoadImage(&rect, block + 6);
        DrawSync(0);
        DataUnpackFree(tim);
    }
    FileRelease(file);
}

/* Looks for room for the wanted size (gVramSearch...) with the lower right corner at `corner`, moved to the left if
   necessary. Returns the right edge that fits, 0 = no room. The area must end within 0x100 pixels
   from the left edge of the texture page in which it starts. */
short VramFitRightEdge(RECT *corner) {
    short x, bottom, top;
    short freeLeft, freeRight;
    short i, left;

    freeLeft = VRAM_ALLOC_LEFT;
    freeRight = VRAM_ALLOC_RIGHT;
    top = corner->y - gVramSearchHeight;
    bottom = corner->y;
    x = corner->x;
    for (i = 0; i < gVramRectCount; i++) {
        if (gVramRects[i].y < bottom && top < gVramRects[i].y + gVramRects[i].h) {
            if (x < gVramRects[i].x + gVramRects[i].w) {
                if (gVramRects[i].x < freeRight) {
                    freeRight = gVramRects[i].x;
                }
            } else {
                if (freeLeft < (short)(gVramRects[i].x + gVramRects[i].w)) {
                    freeLeft = gVramRects[i].x + gVramRects[i].w;
                }
            }
        }
    }
    left = freeRight - gVramSearchWidth;
    if ((freeRight - (left & VRAM_PAGE_X_MASK)) << kVramPixelShift[gVramSearchMode] >= 0x100) {
        left = (freeRight & ~0x3F) - gVramSearchWidth;
    }
    if (left < freeLeft) {
        return 0;
    }
    corner->y = bottom;
    return left + gVramSearchWidth;
}

/* The same, moved upwards: returns the bottom edge that fits, 0 = no room. corner->x may move to the left to a page
   border. */
short VramFitBottomEdge(RECT *corner) {
    short right, bottom, left, top;
    short freeTop, freeBottom;
    short i, newTop;

    left = corner->x - gVramSearchWidth;
    right = corner->x;
    top = corner->y - gVramSearchHeight;
    bottom = corner->y;
    if ((right - (left & VRAM_PAGE_X_MASK)) << kVramPixelShift[gVramSearchMode] > 0x100) {
        right &= VRAM_PAGE_X_MASK;
        left = right - gVramSearchWidth;
    }
    if ((top ^ bottom) & 0xFF00) {
        bottom = gVramSearchHeight + (bottom & ~0xFF);
    }
    freeTop = VRAM_ALLOC_TOP;
    freeBottom = VRAM_ALLOC_BOTTOM;
    for (i = 0; i < gVramRectCount; i++) {
        if (gVramRects[i].x < right && left < gVramRects[i].x + gVramRects[i].w) {
            if (bottom < gVramRects[i].y + gVramRects[i].h) {
                if (gVramRects[i].y < freeBottom) {
                    freeBottom = gVramRects[i].y;
                }
            } else {
                if (freeTop < (short)(gVramRects[i].y + gVramRects[i].h)) {
                    freeTop = gVramRects[i].y + gVramRects[i].h;
                }
            }
        }
    }
    newTop = freeBottom - gVramSearchHeight;
    if (newTop < freeTop) {
        return 0;
    }
    corner->x = right;
    return newTop + gVramSearchHeight;
}

/* Reserves a free area for w x h pixels (mode: depth) and returns it. Candidates for the lower right corner are the
   corner of the whole area and those above and to the left of the reserved ones, tried from right to left. Stops the
   game when there is no room. */
RECT *VramAlloc(short w, short h, short mode) {
    Vec2s corners[2 * VRAM_RECT_MAX + 1];
    short moveUp[2 * VRAM_RECT_MAX + 1]; /* 1 = to the left of an area: may move up, else may move left */
    short count;
    short x, y;
    short i, j, k;
    int shift;

    gVramSearchMode = mode;
    shift = kVramPixelShift[mode];
    corners[0].x = VRAM_ALLOC_RIGHT;
    corners[0].y = VRAM_ALLOC_BOTTOM;
    gVramSearchHeight = h;
    moveUp[0] = 0;
    gVramSearchWidth = (w + (1 << shift) - 1) >> shift;
    count = 1;
    x = y = 0;
    for (i = 0; i < gVramRectCount; i++) {
        x = gVramRects[i].x + gVramRects[i].w;
        y = gVramRects[i].y;
        if (gVramRects[i].y - (short)gVramSearchHeight >= VRAM_ALLOC_TOP) {
            for (j = 0; j < count; j++) {
                if (corners[j].x < x) {
                    break;
                }
                if (x == corners[j].x && corners[j].y < y) {
                    break;
                }
            }
            for (k = count; k > j; k--) {
                corners[k] = corners[k - 1];
                moveUp[k] = moveUp[k - 1];
            }
            count++;
            corners[j].x = x;
            corners[j].y = y;
            moveUp[j] = 0;
        }
        y = gVramRects[i].y + gVramRects[i].h;
        x = gVramRects[i].x;
        if (gVramRects[i].x - (short)gVramSearchWidth >= VRAM_ALLOC_LEFT) {
            for (j = 0; j < count; j++) {
                if (corners[j].x < x) {
                    break;
                }
                if (x == corners[j].x && corners[j].y < y) {
                    break;
                }
            }
            for (k = count; k > j; k--) {
                corners[k] = corners[k - 1];
                moveUp[k] = moveUp[k - 1];
            }
            count++;
            corners[j].x = x;
            corners[j].y = y;
            moveUp[j] = 1;
        }
    }
    for (i = 0; i < count; i++) {
        if (moveUp[i] == 0) {
            x = VramFitRightEdge((RECT *)&corners[i]);
            if (x != 0) {
                y = corners[i].y;
                break;
            }
        } else {
            y = VramFitBottomEdge((RECT *)&corners[i]);
            if (y != 0) {
                x = corners[i].x;
                break;
            }
        }
    }
    if (i < count) {
        if (gVramRectCount >= VRAM_RECT_MAX) {
            FatalError();
            return NULL;
        }
        i = gVramRectCount++;
        gVramRects[i].x = x - gVramSearchWidth;
        gVramRects[i].y = y - gVramSearchHeight;
        gVramRects[i].w = gVramSearchWidth;
        gVramRects[i].h = gVramSearchHeight;
        return &gVramRects[gVramRectCount - 1];
    }
    FatalError();
    return NULL;
}

/* Reserves room for a palette of w colors (in steps of 16, at most a row) and returns its place; it is valid until the
   next call. Stops the game when there is no room. */
RECT *ClutAlloc(short w) {
    short blocks;
    u_short mask;
    u_short bits;
    short row, x;

    blocks = (w + 15) >> 4;
    mask = ~(0xFFFF << blocks);
    for (row = CLUT_ALLOC_ROWS - 1; row >= 0; row--) {
        bits = gClutRowUsage[row];
        if (bits == 0xFFFF) {
            continue;
        }
        for (x = 0; x < 17 - blocks; x++) {
            if ((bits & mask) == 0) {
                int block = x; /* a copy as int: needed for matching */

                gClutRowUsage[row] |= mask << block;
                gClutAllocRect.x = block << 4;
                gClutAllocRect.y = row + CLUT_ALLOC_FIRST_ROW;
                gClutAllocRect.w = w;
                gClutAllocRect.h = 1;
                return &gClutAllocRect;
            }
            bits >>= 1;
        }
    }
    FatalError();
    return NULL;
}

/* Puts the palettes and pictures of a sprite set into VRAM and appends its sprites to gSpriteDefs. Returns the index of
   the first one. All pictures use the last palette.
   The set starts with the bits per pixel, the number of colors and the offset of the palettes (int), which is also the
   end of the entries that follow, 12 bytes each: x, y (drawing offset), w, h, offset of the pixels (int; negative:
   the low 16 bits name the entry with the same picture). */
short SpriteSetLoad(void *data) {
    short count;
    short first;
    short clut;
    short mode;
    short i;
    short *set;
    short *src;
    int offset;
    RECT *rect;
    SpriteDef *sprite;
    short x, y, w, h;

    first = gSpriteDefCount;
    set = data;
    count = (*(short *)(set + 2) - 8) / 12;
    switch (set[0]) {
    default:
        mode = 1;
        break;
    case 4:
        mode = 0;
        break;
    case 8:
        mode = 1;
        break;
    case 16:
    case 24:
        mode = 2;
        break;
    }
    clut = 0;
    if (set[1] != 0) {
        w = 1 << set[0];
        src = (short *)((char *)set + *(int *)(set + 2));
        for (i = set[1]; i > 0; i -= x) {
            x = i; /* colors in this row; w: at most */
            if (w < i) {
                x = w;
            }
            rect = ClutAlloc(x);
            LoadImage(rect, src);
            src += x;
            clut = GetClut(rect->x, rect->y);
        }
    }
    src = set + 4;
    for (i = 0; i < count; i++) {
        x = *src++;
        y = *src++;
        w = *src++;
        h = *src++;
        offset = *(int *)src;
        src += 2;
        if (offset < 0) {
            if (gSpriteDefCount >= SPRITE_DEF_MAX) {
                FatalError();
            }
            gSpriteDefs[gSpriteDefCount] = gSpriteDefs[first + (u_short)offset];
            gSpriteDefCount++;
        } else {
            rect = VramAlloc(w, h, mode);
            LoadImage(rect, (char *)set + offset);
            if (gSpriteDefCount >= SPRITE_DEF_MAX) {
                FatalError();
            }
            sprite = &gSpriteDefs[gSpriteDefCount];
            sprite->x = x;
            sprite->y = y;
            sprite->w = w;
            sprite->h = h;
            gSpriteDefCount++;
            x = rect->x;
            y = rect->y;
            sprite->tpage = GetTPage(mode, 0, x & VRAM_PAGE_X_MASK, rect->y & 0xFF00);
            sprite->u = (x - (x & VRAM_PAGE_X_MASK)) * kPixelsPerVramUnit[mode];
            sprite->v = y & 0xFF;
            sprite->clut = clut;
        }
    }
    return first;
}

/* Clears the right half of VRAM and loads the common textures and those of an area (0-3). */
void BackgroundLoadTextures(short area) {
    RECT rect;

    rect.x = 0x200;
    rect.y = 0;
    rect.w = 0x200;
    rect.h = 0x200;
    ClearImage(&rect, 0, 0, 0);
    TimArchiveLoad("\\BGS.BIN;1", kCommonTimList);
    TimArchiveLoad(kBackgroundFileNames[area], kBackgroundTimLists[area]);
    gWallPatternMode = kWallPatternModes[area];
}

/* Forgets all sprites; at the start of a stage. */
void SpriteDefsReset(void) {
    gSpriteDefCount = 0;
}

/* Allocates the list of areas if there is none, dropping cached files when the heap is full, and makes all free. */
void VramAllocInit(void) {
    short i;

    if (gVramRects == NULL) {
        while ((gVramRects = HeapAlloc(VRAM_RECT_MAX * sizeof(RECT))) == NULL) {
            if (FileCacheEvict() != 0) {
                FatalError();
            }
        }
    }
    gVramRectCount = 0;
    for (i = 0; i < CLUT_ALLOC_ROWS; i++) {
        gClutRowUsage[i] = 0;
    }
}

/* Frees the list of areas, when the uploads are done. */
void VramAllocFree(void) {
    DrawSync(0);
    if (gVramRects != NULL) {
        HeapFree(gVramRects);
        gVramRects = NULL;
    }
}

/* Called at the start of the stage loop. */
void StageInitStub(void) {
}
