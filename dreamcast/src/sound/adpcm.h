/* Decoder for the ADPCM format of the instrument banks and sound effects. */
#ifndef DC_ADPCM_H
#define DC_ADPCM_H

#define ADPCM_BLOCK_SIZE 16
#define ADPCM_BLOCK_SAMPLES 28

/* decoded waveform; the samples from loopStart to length are repeated */
typedef struct {
    int length;
    int loopStart; /* -1 = no loop */
} AdpcmInfo;

/* The most samples that AdpcmDecode writes for size bytes. */
int AdpcmMaxSamples(int size);

/* Decodes a waveform of at most size bytes. */
void AdpcmDecode(const unsigned char *data, int size, short *samples, AdpcmInfo *info);

#endif /* DC_ADPCM_H */
