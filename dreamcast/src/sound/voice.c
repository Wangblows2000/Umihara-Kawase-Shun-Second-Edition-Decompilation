/* Voices on channels of the AICA.

   Envelopes: the curves of the music data are computed here in each frame, because the voice manager of the
   music needs their values, and the envelope generator of the channel follows them: it falls with a constant
   number of dB per second, and in each frame it gets the rate that leads to the value of the next frame. So
   the volume has no steps, and any falling curve is possible. Only the attack uses a rate that is chosen once. */
#include <math.h>
#include <kos/irq.h>
#include <kos/timer.h>
#include <dc/sound/sfxmgr.h>
#include <dc/sound/stream.h>
#include "aica_regs.h"
#include "reverb.h"
#include "voice.h"

#define FRAME_SAMPLES 735 /* 44100 / 60 */
#define VOLUME_MAX 0x3FFF
#define ENVELOPE_MAX 0x7FFF
#define PITCH_MAX 0x3FFF
#define FEW_STEPS 32 /* fewer steps of an envelope are done one by one */

/* attenuation of the envelope generator: 64 units for a factor of 2, silence at 1024; here << 20 */
#define EG_SHIFT 20
#define EG_SILENCE (1024 << EG_SHIFT)
#define EG_RATE_MAX 31
/* A fall to 0 within a frame ends at this attenuation (36 dB) when the curve is at 0. */
#define EG_END_OF_RELEASE (384 << EG_SHIFT)

typedef enum { ENV_ATTACK, ENV_DECAY, ENV_SUSTAIN, ENV_RELEASE } EnvelopePhase;

typedef struct {
    EnvelopePhase phase;
    int level;
    int wait; /* samples until the next step */
} Envelope;

typedef struct {
    int channel;
    Sample sample;
    int pitch;
    unsigned int level;      /* AICA_LEVEL */
    unsigned int directSend; /* AICA_DIRECT_SEND */
    int adsr1;
    int adsr2;
    int isActive;    /* the envelope is above 0 */
    int isKeyed;     /* the key bit of the channel is set */
    int needsPause;  /* the channel can still sound: it has to see the key off before the next key on */
    Envelope envelope;
    unsigned int position; /* played samples << 12, only without a loop */
    int eg;          /* attenuation that the envelope generator has reached */
    int egRate;
    int attackRate;
} Voice;

static Voice gVoices[VOICE_COUNT];
static unsigned int gReverbVoices;
static uint64_t gVoiceTime; /* time of the envelopes in samples */
static int gEgSteps[EG_RATE_MAX + 1]; /* fall per sample for each rate */
static int gEgOfMantissa[128];        /* attenuation of the levels 0x4000 - 0x7FFF */

/* Result of count steps level -= level * factor / 0x8000, rounded up, which takes 0.5 more on the average. */
static int ExponentialFall(int level, int factor, int count) {
    float ratio = factor / 32768.0f;
    float rounding = 0.5f / ratio;
    float base = 1 - ratio;
    float power = level + rounding;

    for (; count > 0; count >>= 1) { /* power *= base ^ count; faster than powf */
        if (count & 1) {
            power *= base;
        }
        base *= base;
    }
    return (int)(power - rounding);
}

/* Moves the envelope on. Returns the number of samples that were left when it reached 0. */
static int EnvelopeRun(Envelope *envelope, int adsr1, int adsr2, int samples) {
    int shift, step, period;
    int isExponential, isFalling;
    int end, count, jump;
    int level = envelope->level;
    EnvelopePhase phase;

    for (;;) {
        phase = envelope->phase;
        end = 0;
        switch (phase) {
        case ENV_ATTACK:
            shift = (adsr1 >> 10) & 0x1F;
            step = 7 - ((adsr1 >> 8) & 3);
            isExponential = adsr1 & 0x8000;
            isFalling = 0;
            break;
        case ENV_DECAY:
            shift = (adsr1 >> 4) & 0xF;
            step = -8;
            isExponential = 1;
            isFalling = 1;
            end = ((adsr1 & 0xF) + 1) << 11;
            break;
        case ENV_SUSTAIN:
            shift = (adsr2 >> 8) & 0x1F;
            isFalling = adsr2 & 0x4000;
            step = isFalling ? -8 + ((adsr2 >> 6) & 3) : 7 - ((adsr2 >> 6) & 3);
            isExponential = adsr2 & 0x8000;
            break;
        default:
            shift = adsr2 & 0x1F;
            step = -8;
            isExponential = adsr2 & 0x20;
            isFalling = 1;
            break;
        }
        period = 1;
        if (shift < 11) {
            step *= 1 << (11 - shift);
        } else {
            period = 1 << (shift - 11);
        }
        do {
            if (envelope->wait > samples) {
                envelope->wait -= samples;
                envelope->level = level;
                return 0;
            }
            samples -= envelope->wait;
            envelope->wait = period;
            if (isExponential && isFalling && samples >= FEW_STEPS * period) {
                jump = ExponentialFall(level, -step, samples / period + 1);
                if (jump > end) {
                    level = jump;
                    samples %= period;
                    continue;
                }
            }
            if (!isExponential) { /* all but one of the steps up to the end of the time or of the curve at once */
                count = isFalling ? (level - 1) / -step : (ENVELOPE_MAX - 1 - level) / step;
                if (count > samples / period) {
                    count = samples / period;
                }
                if (count > 0) {
                    level += step * count;
                    samples -= period * count;
                }
                if (!isFalling && level == ENVELOPE_MAX) {
                    samples %= period; /* sustain without a change */
                }
            }
            if (isFalling) {
                level += isExponential ? (step * level) >> 15 : step;
                if (level <= 0) {
                    envelope->level = 0;
                    return samples;
                }
            } else {
                if (isExponential && level > 0x6000) {
                    envelope->wait = period * 4;
                }
                level += step;
                if (level > ENVELOPE_MAX) {
                    level = ENVELOPE_MAX;
                }
            }
        } while (phase >= ENV_SUSTAIN || (phase == ENV_ATTACK ? level < ENVELOPE_MAX : level > end));
        envelope->phase++;
        envelope->wait = 1;
    }
}

/* Rate of the envelope generator for an attack in about the same time. Its curve starts later than the one of
   the music data, so the full level may come later. */
static int AttackRate(int adsr1) {
    int shift = (adsr1 >> 10) & 0x1F;
    int step = 7 - ((adsr1 >> 8) & 3);
    int length = (adsr1 & 0x8000) ? 0xE000 : 0x8000; /* the last quarter of the exponential one takes 4 times as long */
    int rate = EG_RATE_MAX;
    float time, rateTime;

    time = 1.15f * 1000 / 44100 * length / step * ldexpf(1, shift - 11);
    /* 0.5 ms for rate 29, twice as much for each 2 rates below */
    for (rateTime = 0.5f; time > rateTime * 1.2f && rate > 1; rateTime *= (rate & 1) ? 1.5f : 4.0f / 3) {
        rate--;
    }
    return rate;
}

/* attenuation for a level above 0 */
static int EgFromLevel(int level) {
    int zeros = __builtin_clz(level) - 17; /* below bit 14 */

    return (zeros * 64 << EG_SHIFT) + gEgOfMantissa[((level << zeros) >> 7) & 0x7F];
}

/* Sets the rate that brings the envelope generator to the envelope of the next frame. */
static void VoiceSteer(Voice *voice) {
    Envelope next = voice->envelope;
    int left = EnvelopeRun(&next, voice->adsr1, voice->adsr2, FRAME_SAMPLES);
    int step, rate;

    if (next.phase == ENV_ATTACK) {
        return;
    }
    if (next.level == 0) {
        step = left < FRAME_SAMPLES ? EG_END_OF_RELEASE / (FRAME_SAMPLES - left) : EG_END_OF_RELEASE;
    } else {
        step = (EgFromLevel(next.level) - voice->eg) / FRAME_SAMPLES;
    }
    for (rate = 0; rate < EG_RATE_MAX; rate++) {
        if (step <= (gEgSteps[rate] + gEgSteps[rate + 1]) / 2) {
            break;
        }
    }
    if (rate != voice->egRate) {
        voice->egRate = rate;
        g2_lock_scoped();
        if (voice->isKeyed) {
            AicaWrite(voice->channel + AICA_EG_ATTACK, AICA_EG_RATES(voice->attackRate, 0, rate));
        } else {
            AicaWrite(voice->channel + AICA_EG_RELEASE, AICA_EG_FIXED | rate);
        }
    }
}

/* Moves the envelope and the model of the channel on. */
static void VoiceAdvance(Voice *voice, int samples) {
    int64_t eg;

    if (!voice->isActive) {
        return;
    }
    if (voice->envelope.phase != ENV_ATTACK) {
        eg = voice->eg + (int64_t)gEgSteps[voice->egRate] * samples;
        voice->eg = eg < EG_SILENCE ? eg : EG_SILENCE;
    }
    EnvelopeRun(&voice->envelope, voice->adsr1, voice->adsr2, samples);
    if (voice->sample.loopStart < 0) {
        voice->position += voice->pitch * samples;
        if (voice->position >= (unsigned int)voice->sample.length << 12) {
            voice->envelope.level = 0;
        }
    }
    if (voice->envelope.level == 0) {
        voice->isActive = 0;
    }
}

static void VoiceAdvanceAll(void) {
    uint64_t now = timer_ns_gettime64() * 441 / 10000000;
    int64_t samples = now - gVoiceTime;
    int i;

    gVoiceTime = now;
    if (samples > 44100) {
        samples = 44100;
    }
    for (i = 0; i < VOICE_COUNT; i++) {
        VoiceAdvance(&gVoices[i], samples);
    }
}

/* Reserves the channels and brings them into a defined state. */
void VoiceInit(void) {
    Voice *voice;
    int i, reg;

    snd_stream_init(); /* also starts the sound driver of KallistiOS */
    for (i = 1; i <= EG_RATE_MAX; i++) {
        /* 96 dB take 118.2 s with rate 1, 88.6 s with rate 2, half of it for each 2 rates more */
        gEgSteps[i] = (int)(EG_SILENCE / 44100.0f / ((i & 1) ? 118.2f : 177.2f) * ldexpf(1, i / 2));
    }
    for (i = 0; i < 128; i++) {
        gEgOfMantissa[i] = (int)((8 - log2f(128.5f + i)) * (64 << EG_SHIFT));
    }
    gVoiceTime = timer_ns_gettime64() * 441 / 10000000;
    for (i = 0; i < VOICE_COUNT; i++) {
        voice = &gVoices[i];
        voice->channel = snd_sfx_chn_alloc() * AICA_CHANNEL_SIZE;
        g2_lock_scoped();
        AicaWrite(voice->channel + AICA_PLAY, 0);
        for (reg = AICA_ADDRESS; reg <= AICA_FILTER + 6 * 4; reg += 4) {
            AicaWrite(voice->channel + reg, 0);
        }
        AicaWrite(voice->channel + AICA_EG_RELEASE, AICA_EG_FIXED | EG_RATE_MAX);
        AicaWrite(voice->channel + AICA_LEVEL, 0xFF00 | AICA_FILTER_OFF | AICA_FILTER_FLAT);
        AicaWrite(voice->channel + AICA_PLAY, AICA_KEY_EXECUTE);
    }
}

void VoiceSetSample(int voice, const Sample *sample) {
    gVoices[voice].sample = *sample;
}

void VoiceSetEnvelope(int voice, int adsr1, int adsr2) {
    gVoices[voice].adsr1 = adsr1;
    gVoices[voice].adsr2 = adsr2;
}

/* The channel attenuates both sides in steps of 0.375 dB and one side in steps of 3 dB. The error of the second
   one is divided between the sides, so that their sum has the right power. */
void VoiceSetVolume(int voice, int left, int right) {
    Voice *v = &gVoices[voice];
    float loud = left > right ? left : right;
    float soft = left > right ? right : left;
    float power;
    int pan = 15;
    int level = 0xFF;

    if (loud > 0) {
        if (soft > 0) {
            pan = lrintf(2 * log2f(loud / soft));
            if (pan > 15) {
                pan = 15;
            }
        }
        power = (loud * loud + soft * soft) / (1 + ldexpf(1, -pan));
        level = lrintf(8 * (2 * log2f(VOLUME_MAX) - log2f(power)));
        level = level < 0 ? 0 : level > 0xFF ? 0xFF : level;
    }
    v->level = level << 8 | AICA_FILTER_OFF | AICA_FILTER_FLAT;
    v->directSend = 0xF00 | pan | (left > right ? 0x10 : 0);
    if (v->isActive) {
        g2_lock_scoped();
        AicaWrite(v->channel + AICA_LEVEL, v->level);
        AicaWrite(v->channel + AICA_DIRECT_SEND, v->directSend);
        AicaWrite(v->channel + AICA_DSP_SEND, (gReverbVoices >> voice) & 1 ? ReverbSend(v->directSend) : 0);
    }
}

/* octave (4 bits, signed) and fraction (10 bits) of the pitch */
static unsigned int PitchRegister(int pitch) {
    int octave;

    if (pitch < 0x10) {
        return 8 << 11;
    }
    octave = 31 - __builtin_clz(pitch);
    pitch = octave > 10 ? (pitch + (1 << (octave - 11))) >> (octave - 10) : pitch << (10 - octave);
    if (pitch == 0x800) {
        pitch = 0x400;
        octave++;
    }
    return ((octave - 12) & 0xF) << 11 | (pitch & 0x3FF);
}

void VoiceSetPitch(int voice, int pitch) {
    Voice *v = &gVoices[voice];

    v->pitch = pitch > PITCH_MAX ? PITCH_MAX : pitch;
    if (v->isActive) {
        g2_lock_scoped();
        AicaWrite(v->channel + AICA_PITCH, PitchRegister(v->pitch));
    }
}

void VoiceSetReverb(unsigned int voices) {
    unsigned int changed = gReverbVoices ^ voices;
    int i;

    gReverbVoices = voices;
    for (i = 0; i < VOICE_COUNT; i++) {
        if (((changed >> i) & 1) && gVoices[i].isActive) {
            g2_lock_scoped();
            AicaWrite(gVoices[i].channel + AICA_DSP_SEND,
                      (voices >> i) & 1 ? ReverbSend(gVoices[i].directSend) : 0);
        }
    }
}

static unsigned int PlayRegister(const Voice *voice) {
    return AICA_PCM16 | (voice->sample.loopStart >= 0 ? AICA_LOOP_ON : 0) | voice->sample.address >> 16;
}

/* Clears the key bits. With isEnd the sound stops at once, else the release phase of the envelope starts. */
static void KeysClear(unsigned int voices, int isEnd) {
    Voice *voice;
    int i;

    for (i = 0; i < VOICE_COUNT; i++) {
        voice = &gVoices[i];
        if (!((voices >> i) & 1) || !(voice->isKeyed || (isEnd && voice->isActive))) {
            continue;
        }
        voice->isKeyed = 0;
        voice->needsPause = 1;
        voice->egRate = EG_RATE_MAX + 1; /* not a rate: the register is written in any case */
        if (isEnd || !voice->isActive) {
            voice->isActive = 0;
            g2_lock_scoped();
            AicaWrite(voice->channel + AICA_EG_RELEASE, AICA_EG_FIXED | EG_RATE_MAX);
        } else {
            if (voice->envelope.phase == ENV_ATTACK) {
                voice->eg = EgFromLevel(voice->envelope.level > 0 ? voice->envelope.level : 1);
            }
            voice->envelope.phase = ENV_RELEASE;
            voice->envelope.wait = 1;
            VoiceSteer(voice);
        }
        g2_lock_scoped();
        AicaWrite(voice->channel + AICA_PLAY, PlayRegister(voice) | AICA_KEY_EXECUTE);
    }
}

void VoiceStop(unsigned int voices) {
    irq_disable_scoped(); /* the game thread calls this */

    VoiceAdvanceAll();
    KeysClear(voices, 1);
}

void VoiceKeyOff(unsigned int voices) {
    VoiceAdvanceAll();
    KeysClear(voices, 0);
}

/* all registers but the key */
static void KeyOnRegisters(const Voice *voice, int hasReverb) {
    g2_lock_scoped();
    AicaWrite(voice->channel + AICA_ADDRESS, voice->sample.address & 0xFFFF);
    AicaWrite(voice->channel + AICA_LOOP, voice->sample.loopStart >= 0 ? voice->sample.loopStart : 0);
    AicaWrite(voice->channel + AICA_END, voice->sample.length);
    AicaWrite(voice->channel + AICA_EG_ATTACK, AICA_EG_RATES(voice->attackRate, 0, 0));
    AicaWrite(voice->channel + AICA_EG_RELEASE, AICA_EG_FIXED | EG_RATE_MAX);
    AicaWrite(voice->channel + AICA_PITCH, PitchRegister(voice->pitch));
    AicaWrite(voice->channel + AICA_DSP_SEND, hasReverb ? ReverbSend(voice->directSend) : 0);
    AicaWrite(voice->channel + AICA_DIRECT_SEND, voice->directSend);
    AicaWrite(voice->channel + AICA_LEVEL, voice->level);
}

void VoiceKeyOn(unsigned int voices) {
    Voice *voice;
    int i;
    int needsPause = 0;
    int left = voices;

    if (voices == 0) {
        return;
    }
    VoiceAdvanceAll();
    KeysClear(voices, 1);
    for (i = 0; i < VOICE_COUNT; i++) {
        if ((voices >> i) & 1) {
            needsPause |= gVoices[i].needsPause;
            gVoices[i].needsPause = 0;
        }
    }
    if (needsPause) {
        timer_spin_delay_us(30); /* more than one sample, else a channel does not notice that the key was off */
    }
    for (i = 0; i < VOICE_COUNT; i++) {
        if (!((voices >> i) & 1)) {
            continue;
        }
        voice = &gVoices[i];
        voice->envelope.phase = ENV_ATTACK;
        voice->envelope.level = 0;
        voice->envelope.wait = 1;
        voice->position = 0;
        voice->eg = 0;
        voice->egRate = 0;
        voice->isActive = 1;
        voice->isKeyed = 1;
        voice->attackRate = AttackRate(voice->adsr1);
        KeyOnRegisters(voice, (gReverbVoices >> i) & 1);
        VoiceSteer(voice);
    }
    g2_lock_scoped();
    for (i = 0; i < VOICE_COUNT; i++) {
        if ((voices >> i) & 1) {
            left &= ~(1 << i);
            AicaWrite(gVoices[i].channel + AICA_PLAY,
                      PlayRegister(&gVoices[i]) | AICA_KEY_ON | (left == 0 ? AICA_KEY_EXECUTE : 0));
        }
    }
}

void VoiceUpdate(void) {
    uint64_t lastTime = gVoiceTime;
    unsigned int ended = 0;
    int i;

    VoiceAdvanceAll();
    for (i = 0; i < VOICE_COUNT; i++) {
        if (gVoiceTime - lastTime > 1) {
            gVoices[i].needsPause = 0; /* the key bits are older than one sample */
        }
        if (gVoices[i].isActive) {
            VoiceSteer(&gVoices[i]);
        } else if (gVoices[i].isKeyed) {
            ended |= 1 << i;
        }
    }
    KeysClear(ended, 1);
}

int VoiceGetEnvelope(int voice) {
    return gVoices[voice].isActive ? gVoices[voice].envelope.level : 0;
}

int VoiceIsKeyed(int voice) {
    return gVoices[voice].isKeyed;
}
