/* Decoder for the pictures of the .STR movies: bitstream -> YUV 4:2:2 texture data. */
#ifndef MOVIE_STR_DECODER_H
#define MOVIE_STR_DECODER_H

#define STR_MACROBLOCK 16

/* Builds the tables; before the first picture. */
void StrDecoderInit(void);

/* Decodes one picture. frame: the bitstream with its header of 8 bytes, at least 4 readable bytes behind it;
   width and height: multiples of 16; picture: width * height * 2 bytes, U Y V Y as the PVR reads them. */
void StrDecodePicture(const unsigned short *frame, int width, int height, unsigned char *picture);

#endif /* MOVIE_STR_DECODER_H */
