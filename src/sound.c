/* =========================================
   MUEANG ISARA - SOUND
   The tones are made in code and mixed on the
   EE. The mix goes to the SPU2 through audsrv.

   Build with -DSOUND_HOST_TEST to test the
   mixer on a PC: there is no PS2 audio then,
   but sound_mix() works and can be checked.
   ========================================= */

#include "sound.h"

#include <string.h>
#include <stdio.h>
#include <math.h>

#define SOUND_RATE   22050
#define BLOCK_FRAMES 368      /* one block a frame at 60 frames a second */
#define MAX_VOICES   8
#define PI_F         3.14159265f

/* =========================================
   THE TONES
   A sound is up to three tones. Each tone is
   one wave that slides from f0 to f1 Hz.
   ========================================= */

enum {
    WAVE_SINE = 0,
    WAVE_SQUARE = 1,
    WAVE_NOISE = 2
};

typedef struct {
    int wave;
    float f0;      /* first frequency in Hz */
    float f1;      /* last frequency in Hz */
    float len;     /* seconds, 0 = no tone */
    float vol;     /* 0 to 1 */
    float delay;   /* seconds before the tone starts */
} Tone;

static const Tone recipes[SFX_COUNT][3] = {
    /* footstep: a short soft thud */
    { { WAVE_NOISE,  900.0f,  260.0f, 0.045f, 0.34f, 0.000f },
      { WAVE_SINE,   190.0f,  140.0f, 0.040f, 0.18f, 0.000f },
      { 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f } },

    /* pickup: a small rise */
    { { WAVE_SINE,   520.0f,  900.0f, 0.110f, 0.36f, 0.000f },
      { WAVE_SINE,   980.0f, 1180.0f, 0.090f, 0.24f, 0.110f },
      { 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f } },

    /* task done: two clear notes */
    { { WAVE_SINE,   660.0f,  660.0f, 0.150f, 0.36f, 0.000f },
      { WAVE_SINE,   990.0f,  990.0f, 0.300f, 0.32f, 0.140f },
      { 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f } },

    /* saved: a short rising pair */
    { { WAVE_SINE,   520.0f,  520.0f, 0.090f, 0.34f, 0.000f },
      { WAVE_SINE,   784.0f,  784.0f, 0.200f, 0.32f, 0.095f },
      { 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f } },

    /* save failed: a low buzz that falls */
    { { WAVE_SQUARE, 190.0f,  120.0f, 0.300f, 0.26f, 0.000f },
      { WAVE_SQUARE, 120.0f,   92.0f, 0.260f, 0.20f, 0.000f },
      { 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f } }
};

typedef struct {
    int on;
    int wave;
    float f0;
    float f1;
    float len;
    float vol;
    float delay;
    float t;          /* seconds played */
    float phase;
    unsigned int noise;
} Voice;

static Voice voices[MAX_VOICES];
static int mix_on = 1;

static void stop_all(void)
{
    for(int i=0; i<MAX_VOICES; i++)
        voices[i].on = 0;
}

/* =========================================
   PUBLIC SWITCHES
   ========================================= */

void sound_set_enabled(int on)
{
    mix_on = on ? 1 : 0;

    if(!mix_on)
        stop_all();
}

int sound_enabled(void)
{
    return mix_on;
}

void sound_play(int id)
{
    if(!mix_on || id < 0 || id >= SFX_COUNT)
        return;

    for(int k=0; k<3; k++) {
        const Tone *tone = &recipes[id][k];

        if(tone->len <= 0.0f)
            continue;

        int slot = -1;

        for(int i=0; i<MAX_VOICES; i++) {
            if(!voices[i].on) {
                slot = i;
                break;
            }
        }

        if(slot < 0)
            continue;

        Voice *v = &voices[slot];

        v->on = 1;
        v->wave = tone->wave;
        v->f0 = tone->f0;
        v->f1 = tone->f1;
        v->len = tone->len;
        v->vol = tone->vol;
        v->delay = tone->delay;
        v->t = 0.0f;
        v->phase = 0.0f;
        v->noise = 22222u + (unsigned int)id * 7919u;
    }
}

void sound_note(float hz, float seconds, float volume)
{
    if(!mix_on)
        return;

    for(int i=0; i<MAX_VOICES; i++) {
        Voice *v = &voices[i];

        if(v->on)
            continue;

        memset(v, 0, sizeof(*v));
        v->on = 1;
        v->wave = WAVE_SINE;
        v->f0 = hz;
        v->f1 = hz;
        v->len = seconds;
        v->vol = volume;
        return;
    }
}

/* A slow pentatonic tune, lower and sparser at night. */
void sound_music_tick(int night)
{
    static const float scale[6] = {
        261.6f, 293.7f, 329.6f, 392.0f, 440.0f, 523.3f
    };
    static const int tune[32] = {
        0, 2, 3, -1, 4, 3, 2, -1, 1, 2, 4, -1, 3, -1, -1, -1,
        2, 3, 5, -1, 4, 3, 4, -1, 2, 1, 0, -1, 0, -1, -1, -1
    };
    static int wait = 0;
    static int step = 0;

    if(!mix_on || --wait > 0)
        return;

    wait = night ? 34 : 24;

    int n = tune[step % 32];

    if(n >= 0)
        sound_note(scale[n] * (night ? 0.5f : 1.0f), 0.7f, 0.07f);

    if(step % 8 == 0)
        sound_note(scale[(step / 8) % 2 ? 3 : 0] * 0.5f, 1.4f, 0.06f);

    step++;
}

/* =========================================
   THE MIXER
   ========================================= */

static float voice_sample(Voice *v)
{
    float f = v->f0 + (v->f1 - v->f0) * (v->t / v->len);
    float s;

    if(v->wave == WAVE_SINE) {
        s = sinf(v->phase);
    }
    else if(v->wave == WAVE_SQUARE) {
        s = (v->phase < PI_F) ? 1.0f : -1.0f;
    }
    else {
        v->noise = v->noise * 1103515245u + 12345u;
        s = (float)((v->noise >> 16) & 0xFFFFu) / 32768.0f - 1.0f;
    }

    v->phase += 2.0f * PI_F * f / (float)SOUND_RATE;

    if(v->phase > 2.0f * PI_F)
        v->phase -= 2.0f * PI_F;

    /* Soft attack, then a fade over the last 50 ms. */
    float env = 1.0f;

    if(v->t < 0.008f)
        env = v->t / 0.008f;

    float left = v->len - v->t;

    if(left < 0.05f)
        env *= (left > 0.0f) ? left / 0.05f : 0.0f;

    v->t += 1.0f / (float)SOUND_RATE;

    return s * env * v->vol;
}

int sound_mix(short *out, int frames)
{
    int active = 0;

    if(out == NULL || frames <= 0)
        return 0;

    memset(out, 0, (size_t)frames * 2 * sizeof(short));

    if(!mix_on)
        return 0;

    for(int i=0; i<MAX_VOICES; i++) {
        if(voices[i].on)
            active = 1;
    }

    if(!active)
        return 0;

    float step = (float)frames / (float)SOUND_RATE;

    for(int i=0; i<MAX_VOICES; i++) {
        Voice *v = &voices[i];

        if(!v->on)
            continue;

        if(v->delay > 0.0f) {
            v->delay -= step;

            if(v->delay > 0.0f)
                continue;
        }

        for(int f=0; f<frames; f++) {
            if(!v->on)
                break;

            float s = voice_sample(v);
            int mix = (int)out[f * 2] + (int)(s * 16384.0f);

            if(mix > 32767) mix = 32767;
            if(mix < -32768) mix = -32768;

            out[f * 2] = (short)mix;
            out[f * 2 + 1] = (short)mix;

            if(v->t >= v->len)
                v->on = 0;
        }
    }

    return 1;
}

/* =========================================
   PC BUILD: NO PS2 AUDIO
   ========================================= */

#ifdef SOUND_HOST_TEST

int sound_init(void)
{
    return 1;
}

void sound_tick(void)
{
    short block[BLOCK_FRAMES * 2];

    sound_mix(block, BLOCK_FRAMES);
}

/* =========================================
   PS2 BUILD: audsrv AND THE SPU2
   ========================================= */

#else

#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <audsrv.h>
#include <sbv_patches.h>

/* audsrv.irx is linked into the ELF by the Makefile. */
extern unsigned char audsrv_irx[];
extern unsigned int size_audsrv_irx;

static int sound_ready = 0;
static short block[BLOCK_FRAMES * 2];

int sound_init(void)
{
    int mod_res = 0;

    if(sound_ready)
        return 1;

    /* libsd drives the SPU2; audsrv sits above it. */
    SifLoadFileInit();
    SifLoadModule("rom0:LIBSD", 0, NULL);

    /* Retail consoles refuse modules from memory without this patch. */
    sbv_patch_enable_lmb();

    if(SifExecModuleBuffer(audsrv_irx, size_audsrv_irx, 0, NULL, &mod_res) < 0) {
        printf("[Sound] audsrv.irx did not load\n");
        return 0;
    }

    if(audsrv_init() != AUDSRV_ERR_NOERROR) {
        printf("[Sound] audsrv did not start: %s\n",
               audsrv_get_error_string());
        return 0;
    }

    struct audsrv_fmt_t fmt;

    fmt.freq = SOUND_RATE;
    fmt.bits = 16;
    fmt.channels = 2;

    if(audsrv_set_format(&fmt) != AUDSRV_ERR_NOERROR) {
        printf("[Sound] audsrv refused the format: %s\n",
               audsrv_get_error_string());
        return 0;
    }

    audsrv_set_volume(MAX_VOLUME);

    sound_ready = 1;

    printf("[Sound] ready\n");

    return 1;
}

void sound_tick(void)
{
    if(!sound_ready || !mix_on)
        return;

    int bytes = BLOCK_FRAMES * 2 * (int)sizeof(short);

    /* Keep about 50 ms queued and never make the frame wait. */
    for(int i=0; i<2; i++) {
        if(audsrv_queued() >= bytes * 3 || audsrv_available() < bytes)
            break;

        sound_mix(block, BLOCK_FRAMES);
        audsrv_play_audio((const char *)block, bytes);
    }
}

#endif
