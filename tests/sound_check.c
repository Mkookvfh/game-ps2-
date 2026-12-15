/* =========================================
   HOST CHECK FOR THE SOUND MIXER
   Runs on a PC, not on the PS2. The PS2
   audio driver is left out, so only the
   tones and the on/off switch are checked.

   Build and run:
     gcc -std=gnu99 -O1 -DSOUND_HOST_TEST -I. -Isrc \
         tests/sound_check.c src/sound.c -lm -o /tmp/sound_check
     /tmp/sound_check
   ========================================= */

#include <stdio.h>
#include <string.h>

#include "sound.h"

#define BLOCK 368

static int fails = 0;
static short block[BLOCK * 2];

static void check(int ok, const char *what)
{
    if(ok) {
        printf("  ok   %s\n", what);
    }
    else {
        printf("  FAIL %s\n", what);
        fails++;
    }
}

/* Mix blocks until the sound ends. Returns the block count. */
static int play_until_silent(int id, int max_blocks, int *peak)
{
    int blocks = 0;
    int loud = 0;

    *peak = 0;

    sound_play(id);

    while(blocks < max_blocks) {
        int mixed = sound_mix(block, BLOCK);

        blocks++;

        for(int i=0; i<BLOCK*2; i++) {
            int v = block[i];

            if(v < 0)
                v = -v;

            if(v > *peak)
                *peak = v;
            if(v != 0)
                loud = 1;
        }

        if(!mixed)
            break;
    }

    return loud ? blocks : 0;
}

int main(void)
{
    int peak = 0;
    int blocks;

    printf("Sound mixer checks\n");

    sound_set_enabled(1);

    /* 1. Nothing played: silence */
    memset(block, 1, sizeof(block));

    check(sound_mix(block, BLOCK) == 0, "an idle mixer reports silence");
    check(block[0] == 0 && block[BLOCK*2-1] == 0, "an idle mixer writes zeros");

    /* 2. A footstep makes sound and stops by itself */
    blocks = play_until_silent(SFX_STEP, 40, &peak);

    check(blocks > 0, "a footstep makes sound");
    check(peak > 1000, "the footstep is audible");
    check(blocks <= 8, "the footstep is short");

    /* 3. The save answers are longer and still finish */
    blocks = play_until_silent(SFX_SAVE_OK, 80, &peak);

    check(blocks > 4, "the saved tone is longer than a step");
    check(peak > 1000, "the saved tone is audible");

    blocks = play_until_silent(SFX_SAVE_FAIL, 80, &peak);

    check(blocks > 4, "the failed-save tone is longer than a step");
    check(peak > 1000, "the failed-save tone is audible");

    /* 4. A finished sound leaves the mixer silent */
    check(sound_mix(block, BLOCK) == 0, "the mixer goes quiet after a tone");

    /* 5. Sound off: play does nothing and the block is silent */
    sound_play(SFX_TASK);
    sound_set_enabled(0);

    check(sound_enabled() == 0, "sound can be turned off");

    memset(block, 1, sizeof(block));
    check(sound_mix(block, BLOCK) == 0, "a muted mixer reports silence");
    check(block[0] == 0 && block[BLOCK*2-1] == 0, "a muted mixer writes zeros");

    sound_play(SFX_TASK);
    check(sound_mix(block, BLOCK) == 0, "a muted mixer plays no sound");

    /* 6. Turning sound back on does not replay the old tones */
    sound_set_enabled(1);

    check(sound_enabled() == 1, "sound can be turned on again");
    check(sound_mix(block, BLOCK) == 0, "turning off cut the old tones");

    /* 7. Many tones at once do not clip past 16 bits */
    for(int i=0; i<20; i++)
        sound_play(SFX_TASK);

    peak = 0;

    for(int b=0; b<30; b++) {
        sound_mix(block, BLOCK);

        for(int i=0; i<BLOCK*2; i++) {
            int v = block[i];

            if(v < 0)
                v = -v;

            if(v > peak)
                peak = v;
        }
    }

    check(peak <= 32767, "many tones at once stay inside 16 bits");
    check(peak > 1000, "many tones at once still make sound");

    /* Ambient drone: on makes sound, off gives silence. */
    sound_set_enabled(1);
    sound_ambient_set(1);
    sound_mix(block, BLOCK);
    {
        int ap = 0;

        for(int i=0; i<BLOCK*2; i++) {
            int v = block[i];

            if(v < 0) v = -v;
            if(v > ap) ap = v;
        }

        check(ap > 0, "ambient drone makes sound");
    }
    sound_ambient_set(0);
    sound_mix(block, BLOCK);
    {
        int ap = 0;

        for(int i=0; i<BLOCK*2; i++) {
            int v = block[i];

            if(v < 0) v = -v;
            if(v > ap) ap = v;
        }

        check(ap == 0, "ambient off gives silence");
    }

    printf("\n%s\n", fails ? "SOUND CHECKS FAILED" : "ALL SOUND CHECKS PASS");

    return fails ? 1 : 0;
}
