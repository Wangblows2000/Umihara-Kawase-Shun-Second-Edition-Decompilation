/* The display of the VMU: dreamcast/src/vmu_lcd.c. Only plain C types, because this header is included with the
   headers of the game and with those of KallistiOS. */
#ifndef DREAMCAST_VMU_LCD_H
#define DREAMCAST_VMU_LCD_H

/* Shows a field number and the lives. The lives are read in every vertical blank until the fish comes back. */
void VmuLcdShowField(int number, const short *lives);
/* Shows the fish; delay: vertical blanks for which the numbers stay before that. */
void VmuLcdShowFish(int delay);

/* Between the two nothing is sent to a VMU: for accesses to the memory card. Hold returns 0. */
int VmuLcdHold(void);
void VmuLcdRelease(void);

/* Called after the VSync callback, when the controller has been read. canSend: enough of the frame is left for a
   transfer. */
void VmuLcdUpdate(int canSend);

/* What is on the display, for tests */
typedef struct {
    short isField;   /* 0 = the fish */
    short field;
    short lives;
    short fishStep;
    int sent;        /* pictures sent, to all displays together */
    int failed;      /* pictures that were not accepted */
    int transferMax; /* longest transfer in microseconds */
} VmuLcdState;

extern volatile VmuLcdState gVmuLcdState;

#endif /* DREAMCAST_VMU_LCD_H */
