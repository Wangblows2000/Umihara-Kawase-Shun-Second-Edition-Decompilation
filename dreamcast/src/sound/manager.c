/* The hardware part of the voice manager of libsnd: voices, reverb and instrument banks. The rest of the library
   and the sequencer are the original code; they leave their results in _svm_sreg_buf and in the key bits. */
#include <stdlib.h>
#include <string.h>
#include "libsnd/libsnd_int.h"
#include "platform_dc.h"
#include "reverb.h"
#include "sample.h"
#include "sound_dc.h"
#include "voice.h"

#define VAG_MAX 256
#define BANK_NAME_LENGTH 32
#define TICK_RATE 60
#define FREE_AFTER_TICKS 15 /* a voice is free after this time with envelope 0 */
#define PROGRAM_NONE 0xFF

extern long _svm_envx_ptr;

/* The waveforms of the last bank; only one is open at a time. They stay in the sound memory after it was closed, because
   the same song often starts again and to decode them takes 0.2 s. */
static char gBankName[BANK_NAME_LENGTH];
static Sample gBankSamples[VAG_MAX];
static u_short gBankStarts[VAG_MAX]; /* place in the file in 8 bytes, the address that the library uses */
static int gBankSampleCount;

static int gReverbIsOn;
static int gReverbVolume;

void SsInit(void) {
    int i, j;

    VoiceInit();
    ReverbInit();
    _SsVmInit(24);
    for (i = 0; i < SND_SEQ_MAX; i++) {
        for (j = 0; j < 16; j++) {
            _SsMarkCallback[i][j] = NULL;
        }
    }
    VBLANK_MINUS = TICK_RATE;
    _snd_openflag = 0;
    _snd_ev_flag = 0;
}

/* Resets the voice manager. */
void _SsVmInit(char voices) {
    int i;

    _spu_setInTransfer(0);
    _svm_damper = 0;
    for (i = 0; i < SVM_VAB_MAX; i++) {
        _svm_vab_used[i] = 0;
    }
    _svm_vab_count = 0;
    spuVmMaxVoice = voices;
    for (i = 0; i < VOICE_COUNT; i++) {
        memset(&_svm_voice[i], 0, sizeof(_svm_voice[i]));
        _svm_voice[i].age = 24;
        _svm_voice[i].vag = VAG_NOISE;
        _svm_voice[i].seq_sep_no = -1;
        _svm_voice[i].tone = PROGRAM_NONE;
        _svm_voice[i].pan = 64;
    }
    _svm_rattr.mode = SPU_REV_MODE_OFF;
    _svm_auto_kof_mode = 0;
    _svm_stereo_mono = 0;
    kMaxPrograms = 128;
}

/* new notes get a longer release */
void _SsVmDamperOn(void) {
    _svm_damper = 2;
}

static void SetVoiceSample(int voice, u_short start) {
    int i;

    for (i = 0; i < gBankSampleCount; i++) {
        if (gBankStarts[i] == start && gBankSamples[i].length != 0) {
            VoiceSetSample(voice, &gBankSamples[i]);
            break;
        }
    }
}

/* Called at each tick: frees the voices that have ended and starts, changes and ends the sounds. */
void _SsVmFlush(void) {
    u_short *registers;
    u_long silent;
    int i;

    VoiceUpdate();
    _svm_envx_ptr = (_svm_envx_ptr + 1) & 0xF;
    _svm_envx_hist[_svm_envx_ptr] = 0;
    for (i = 0; i < spuVmMaxVoice; i++) {
        _svm_voice[i].envx = VoiceGetEnvelope(i);
        if (_svm_voice[i].envx == 0) {
            _svm_envx_hist[_svm_envx_ptr] |= 1 << i;
        }
    }
    silent = -1;
    for (i = 0; i < FREE_AFTER_TICKS; i++) {
        silent &= _svm_envx_hist[i];
    }
    for (i = 0; i < spuVmMaxVoice; i++) {
        if ((silent >> i) & 1) {
            _svm_voice[i].keystat = 0;
        }
    }

    for (i = 0; i < VOICE_COUNT; i++) {
        registers = &_svm_sreg_buf[i * 8];
        if (_svm_sreg_dirty[i] & SVM_DIRTY_VOLL) {
            VoiceSetVolume(i, registers[0], registers[1]);
        }
        if (_svm_sreg_dirty[i] & SVM_DIRTY_PITCH) {
            VoiceSetPitch(i, registers[2]);
        }
        if (_svm_sreg_dirty[i] & SVM_DIRTY_ADDR) {
            SetVoiceSample(i, registers[3]);
        }
        if (_svm_sreg_dirty[i] & SVM_DIRTY_ADSR1) {
            VoiceSetEnvelope(i, registers[4], registers[5]);
        }
        _svm_sreg_dirty[i] = 0;
    }
    _svm_okon1 &= ~_svm_okof1;
    _svm_okon2 &= ~_svm_okof2;
    VoiceSetReverb(_svm_orev2 << 16 | _svm_orev1);
    VoiceKeyOff(_svm_okof2 << 16 | _svm_okof1);
    VoiceKeyOn(_svm_okon2 << 16 | _svm_okon1);
    _svm_okof1 = 0;
    _svm_okof2 = 0;
    _svm_okon1 = 0;
    _svm_okon2 = 0;
}

static void UpdateReverbVolume(void) {
    ReverbSetVolume(gReverbIsOn ? gReverbVolume : 0);
}

long SpuSetReverb(long isOn) {
    gReverbIsOn = isOn;
    UpdateReverbVolume();
    return isOn;
}

/* A new type starts with volume 0. Delay and feedback only matter for types that the game does not use. */
long SpuSetReverbModeParam(SpuReverbAttr *attr) {
    if (attr->mask & SPU_REV_MODE) {
        gReverbVolume = 0;
        if (attr->mode != SPU_REV_MODE_OFF) {
            ReverbSetType(attr->mode == SPU_REV_MODE_HALL ? REVERB_HALL : REVERB_STUDIO);
        }
    }
    if (attr->mask & SPU_REV_DEPTHL) {
        gReverbVolume = attr->depth.left;
    }
    UpdateReverbVolume();
    return 0;
}

/* 0-127, always the same for both sides */
void SsUtSetReverbDepth(short left, short right) {
    _svm_rattr.mask = SPU_REV_DEPTHL | SPU_REV_DEPTHR;
    _svm_rattr.depth.left = left * 0x7FFF / 127;
    _svm_rattr.depth.right = right * 0x7FFF / 127;
    SpuSetReverbModeParam(&_svm_rattr);
}

void SsSetRVol(short left, short right) {
    SsUtSetReverbDepth(left, right);
}

/* Called by SsVabClose. The last notes may still sound; nothing overwrites the memory before the next bank is loaded. */
void SpuFree(u_long address) {
}

/* Decodes the waveforms of a bank into the sound memory, in place of those of the last one. */
static void BankLoadSamples(const char *name, const VabHdr *header) {
    const u_short *sizes;
    const u_char *file;
    void *buffer;
    int fileSize;
    int i, size, start;

    for (i = 0; i < gBankSampleCount; i++) {
        SampleFree(&gBankSamples[i]);
    }
    file = SampleReadFile(name, &fileSize, &buffer);
    /* behind the header, the table of programs and the tones; the first size is not one of a waveform */
    sizes = (const u_short *)((const u_char *)header + sizeof(VabHdr) + 128 * sizeof(ProgAtr)
                              + header->ps * 16 * sizeof(VagAtr));
    start = sizes[0] * 8;
    for (i = 0; i < header->vs; i++) {
        size = sizes[i + 1] * 8;
        if (start + size > fileSize) {
            PlatformFatalError();
        }
        gBankStarts[i] = start >> 3;
        SampleLoad(&gBankSamples[i], file + start, size);
        start += size;
    }
    gBankSampleCount = header->vs;
    free(buffer);
}

short SoundBankLoad(const char *name, void *vabHeader) {
    short vab = SsVabOpenHeadSticky(vabHeader, -1, 0);

    if (vab == -1) {
        PlatformFatalError();
    }
    VoiceStop((1 << spuVmMaxVoice) - 1);
    if (strcmp(gBankName, name) != 0) {
        BankLoadSamples(name, vabHeader);
        strlcpy(gBankName, name, sizeof(gBankName));
    }
    _svm_vab_used[vab] = 1; /* the waveforms are loaded */
    _spu_setInTransfer(0);
    return vab;
}
