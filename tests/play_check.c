/* Host check for spirit lights and gloom.
   gcc -std=gnu99 -DSAVE_HOST_TEST -Isrc tests/play_check.c src/play.c src/story.c src/save.c -lm -o /tmp/play_check */
#include <stdio.h>
#include <math.h>
#include "play.h"

static int fails = 0;
#define CHECK(c, m) do { if(!(c)) { printf("FAIL: %s\n", m); fails++; } else printf("  ok   %s\n", m); } while(0)

int main(void)
{
    play_reset();

    for(int a=0; a<AREA_COUNT; a++) {
        const AreaInfo *ai = story_area_info(a);
        int sane = 1;

        for(int i=0; i<ORBS_PER_AREA; i++) {
            float x, h;
            play_orb(a, i, &x, &h);
            if(x < 100.0f || x > ai->width - 100.0f || h < 20.0f || h > 270.0f) sane = 0;
        }

        for(int i=0; i<GLOOM_PER_AREA; i++)
            for(float t=0.0f; t<2000.0f; t+=7.0f) {
                float x = play_gloom_x(a, i, t);
                if(x < 150.0f || x > ai->width - 150.0f) sane = 0;
                if(ai->river && x > 1130.0f && x < 1470.0f) sane = 0;
            }

        CHECK(sane, "lights and gloom stay in reach and out of the river");
    }

    CHECK(play_orb_take(0, 3) == 1, "first light starts a chain");
    CHECK(play_orb_take(0, 4) == 2, "second light grows the chain");
    CHECK(play_orb_take(0, 4) == 0, "a light cannot be taken twice");
    play_gloom_kill(1);
    CHECK(!play_gloom_alive(1) && play_gloom_kills() == 1, "a gloom can be stomped");
    play_combo_bump();
    CHECK(play_combo() == 3, "a stomp extends the chain");
    play_combo_reset();
    CHECK(play_combo() == 0, "being hit breaks the chain");
    play_gloom_reset();
    CHECK(play_gloom_alive(1), "gloom return in a new valley");

    printf("\n%s\n", fails ? "PLAY CHECKS FAILED" : "ALL PLAY CHECKS PASS");
    return fails ? 1 : 0;
}
