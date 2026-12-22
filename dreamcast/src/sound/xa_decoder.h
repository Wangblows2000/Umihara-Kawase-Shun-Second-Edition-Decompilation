/* Decoder for the sound groups of XA tracks: 4 bit ADPCM, stereo, 37800 Hz. The result has 44100 Hz. */
#ifndef DC_XA_DECODER_H
#define DC_XA_DECODER_H

#define XA_GROUP_SIZE 128
#define XA_GROUP_SAMPLES 112 /* for each side */
#define XA_GROUP_OUTPUT 131  /* the most samples that XaDecodeGroup writes for each side */
#define XA_FILTER_LENGTH 16

typedef struct {
    int previous[2];
    int beforePrevious[2];
    short history[2][XA_FILTER_LENGTH + XA_GROUP_SAMPLES];
    int phase; /* place of the next output between two samples, in 1/7 */
} XaDecoder;

void XaDecoderInit(XaDecoder *decoder);

/* Returns the number of samples for each side. */
int XaDecodeGroup(XaDecoder *decoder, const unsigned char *group, short *outputLeft, short *outputRight);

#endif /* DC_XA_DECODER_H */
