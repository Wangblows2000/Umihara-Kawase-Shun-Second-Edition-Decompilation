/* Reads a .STR movie from the disc: the pictures for the decoder, the sound for str_sound.c, and the clock of the
   movie. No types of the game or of KallistiOS here: both sides include this file. */
#ifndef MOVIE_STR_STREAM_H
#define MOVIE_STR_STREAM_H

/* one picture as it is in the stream */
typedef struct {
    int number; /* from 1 on */
    int width;
    int height;
    int sector; /* number of its last sector in the file: the drive of the PS1 delivered it then */
    const unsigned short *data; /* for StrDecodePicture; valid until the next StrReadFrame */
} StrFrame;

/* Opens the file and fills the buffers; the clock starts with the first StrWaitFrame. sectorsPerSecond: 75 or 150,
   the speed of the original drive; volume: 0-255. Returns 0 if the file cannot be opened. */
int StrOpen(const char *path, int sectorsPerSecond, int volume);

/* Takes the next picture from the stream. Returns 0 at the end of the file or after an error of the drive. */
int StrReadFrame(StrFrame *frame);

/* Waits until the picture would have been complete on the PS1 before the next VBlank. */
void StrWaitFrame(const StrFrame *frame);

/* Copies a decoded picture (width * 2 bytes per line) to a texture with textureWidth texels per line. */
void StrUploadPicture(void *texture, int textureWidth, const unsigned char *picture, int width, int height);

/* Stops the sound and the reading. */
void StrClose(void);

#endif /* MOVIE_STR_STREAM_H */
