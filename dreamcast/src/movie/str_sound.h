/* The XA sound of a .STR movie. */
#ifndef MOVIE_STR_SOUND_H
#define MOVIE_STR_SOUND_H

#define STR_SECTOR_SIZE 2336 /* subheader (8 bytes), data, error correction */

/* Prepares the sound. next returns the next sound sector, valid until the next call, or NULL if there is none.
   volume: 255 = that of the XA tracks in the game. */
void StrSoundOpen(const unsigned char *(*next)(void), int volume);

/* Starts it; the sectors for the first 0.2 seconds have to be there. */
void StrSoundStart(void);

void StrSoundClose(void);

#endif /* MOVIE_STR_SOUND_H */
