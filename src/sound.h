/* =========================================
   MUEANG ISARA - SOUND
   A few short tones made in code: footsteps,
   a pickup, a finished task and the two save
   answers. No sound files are needed.
   ========================================= */

#ifndef SOUND_H
#define SOUND_H

enum {
    SFX_STEP = 0,      /* one foot on the ground */
    SFX_PICKUP = 1,    /* a herb, lamp or flower */
    SFX_TASK = 2,      /* a task is done */
    SFX_SAVE_OK = 3,   /* the card write worked */
    SFX_SAVE_FAIL = 4, /* the card write failed */
    SFX_COUNT = 5
};

/* Starts the PS2 audio. Returns 1 when sound can play.
   A failed start is silent, never a stop for the game. */
int sound_init(void);

/* Turns sound on or off. An off switch also cuts every tone. */
void sound_set_enabled(int on);
int sound_enabled(void);

/* Starts one sound. Does nothing when sound is off. */
void sound_play(int id);

/* Sends the next short block to the PS2. Call once a frame. */
void sound_tick(void);

/* One soft sine note, used by orbs and music. */
void sound_note(float hz, float seconds, float volume);

/* Quiet valley music. Call once a frame. */
void sound_music_tick(int night);

/* The mixer alone, used by sound_tick and by the PC check.
   Writes interleaved stereo 16-bit samples. Returns 1 when
   any tone was mixed, 0 when the block is silence. */
int sound_mix(short *out, int frames);

#endif
