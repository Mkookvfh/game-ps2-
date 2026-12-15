#include "play.h"
#include <math.h>
#include <string.h>

static unsigned int taken[AREA_COUNT];
static Spark sparks[SPARK_MAX];
static int spark_next = 0;
static int combo = 0;
static int combo_timer = 0;

/* 30 walk into it, 120 jump, 190 double jump, 260 mushroom */
static const float heights[ORBS_PER_AREA] = {
    30.0f, 120.0f, 190.0f, 260.0f, 120.0f, 30.0f,
    190.0f, 260.0f, 120.0f, 30.0f, 260.0f, 190.0f
};

void play_orb(int area, int i, float *x, float *height)
{
    float width = story_area_info(area)->width;

    *x = 210.0f + (float)i * (width - 420.0f) / (float)(ORBS_PER_AREA - 1);
    *height = heights[(i + area * 2) % ORBS_PER_AREA];

    /* Never tempt the walker down into the water */
    if(story_area_info(area)->river && *x > 1120.0f && *x < 1480.0f &&
       *height < 120.0f)
        *height = 120.0f;
}

/* One mushroom under each of the first three high lights */
float play_mushroom_x(int area, int index)
{
    int found = 0;

    for(int i=0; i<ORBS_PER_AREA; i++) {
        float x, h;

        play_orb(area, i, &x, &h);

        if(h < 250.0f)
            continue;

        /* none in the river */
        if(story_area_info(area)->river && x > 1140.0f && x < 1480.0f)
            continue;

        if(found++ == index)
            return x - 46.0f;
    }

    return -1000.0f;
}

static int gloom_alive[GLOOM_PER_AREA] = {1, 1, 1};
static int gloom_kills = 0;

float play_gloom_x(int area, int i, float t)
{
    static const float where[GLOOM_PER_AREA] = {0.18f, 0.62f, 0.82f};

    return story_area_info(area)->width * where[i] +
           sinf(t * 0.012f + (float)i * 2.1f) * 130.0f;
}

int play_gloom_alive(int i) { return gloom_alive[i]; }
void play_gloom_kill(int i) { if(gloom_alive[i]) { gloom_alive[i] = 0; gloom_kills++; } }
int play_gloom_kills(void) { return gloom_kills; }

void play_gloom_reset(void)
{
    for(int i=0; i<GLOOM_PER_AREA; i++)
        gloom_alive[i] = 1;
}

void play_combo_bump(void)
{
    combo++;
    combo_timer = COMBO_FRAMES;
}

void play_combo_reset(void)
{
    combo = 0;
    combo_timer = 0;
}

void play_reset(void)
{
    gloom_kills = 0;
    play_gloom_reset();
    memset(taken, 0, sizeof(taken));
    play_sparks_clear();
    combo = 0;
    combo_timer = 0;
}

void play_tick(void)
{
    if(combo_timer > 0 && --combo_timer == 0)
        combo = 0;

    for(int i=0; i<SPARK_MAX; i++) {
        Spark *s = &sparks[i];

        if(s->life <= 0)
            continue;

        s->life--;
        s->x += s->vx;
        s->y += s->vy;
        s->vy += 0.12f;
    }
}

int play_orb_taken(int area, int i)
{
    return (taken[area] >> i) & 1u;
}

int play_orb_take(int area, int i)
{
    if(play_orb_taken(area, i))
        return 0;

    taken[area] |= 1u << i;
    combo++;
    combo_timer = COMBO_FRAMES;

    return combo;
}

int play_orbs_in(int area)
{
    int n = 0;

    for(int i=0; i<ORBS_PER_AREA; i++)
        n += play_orb_taken(area, i);

    return n;
}

int play_orbs_total(void)
{
    int n = 0;

    for(int a=0; a<AREA_COUNT; a++)
        n += play_orbs_in(a);

    return n;
}

int play_valleys_lit(void)
{
    int n = 0;

    for(int a=0; a<AREA_COUNT; a++)
        n += (play_orbs_in(a) == ORBS_PER_AREA);

    return n;
}

int play_combo(void)
{
    return combo;
}

void play_burst(float x, float y, int tone, int count)
{
    for(int i=0; i<count; i++) {
        Spark *s = &sparks[spark_next];
        float a = 6.2831853f * (float)i / (float)count;
        float speed = 1.4f + (float)(i % 3) * 0.9f;

        spark_next = (spark_next + 1) % SPARK_MAX;

        s->x = x;
        s->y = y;
        s->vx = cosf(a) * speed;
        s->vy = sinf(a) * speed - 1.0f;
        s->life = 26 + (i % 5) * 4;
        s->tone = tone;
    }
}

void play_sparks_clear(void)
{
    memset(sparks, 0, sizeof(sparks));
}

const Spark *play_spark(int i)
{
    return &sparks[i];
}

void play_save_to(unsigned int *bits)
{
    memcpy(bits, taken, sizeof(taken));
}

void play_load_from(const unsigned int *bits)
{
    for(int a=0; a<AREA_COUNT; a++)
        taken[a] = bits[a] & ((1u << ORBS_PER_AREA) - 1u);
}
