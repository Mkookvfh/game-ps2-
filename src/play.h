/* Spirit lights, bounce mushrooms and sparkles. No PS2 calls here. */
#ifndef PLAY_H
#define PLAY_H

#include "story.h"

#define ORBS_PER_AREA 12
#define MUSH_PER_AREA 3
#define SPARK_MAX     96
#define COMBO_FRAMES  150

typedef struct {
    float x, y, vx, vy;
    int life;
    int tone;       /* colour index for the renderer */
} Spark;

void play_reset(void);
void play_tick(void);                 /* once a frame */

/* Orb position: x in the valley, height above the ground. */
void play_orb(int area, int i, float *x, float *height);
int play_orb_taken(int area, int i);
/* Takes an orb. Returns the combo count (1, 2, 3...) or 0. */
int play_orb_take(int area, int i);
int play_orbs_in(int area);
int play_orbs_total(void);
int play_valleys_lit(void);
int play_combo(void);                 /* 0 when the combo ran out */

float play_mushroom_x(int area, int i);

void play_burst(float x, float y, int tone, int count);
/* Gloom: small dark spirits that patrol. Stomp or dash through them. */
#define GLOOM_PER_AREA 3
float play_gloom_x(int area, int i, float t);
int play_gloom_alive(int i);
void play_gloom_kill(int i);
void play_gloom_reset(void);      /* they come back when you enter a valley */
int play_gloom_kills(void);
void play_combo_bump(void);       /* a stomp keeps the light chain alive */
void play_combo_reset(void);

void play_sparks_clear(void);
const Spark *play_spark(int i);

void play_save_to(unsigned int *bits);
void play_load_from(const unsigned int *bits);

#endif
