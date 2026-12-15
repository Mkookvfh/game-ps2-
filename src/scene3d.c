/* =========================================
   MUEANG ISARA - VALLEY WALK
   A 2D side-view nature walk for PS2.
   No enemies. Seven valleys, sixteen villagers
   with daily schedules, thirty two tasks,
   spirit lights and a sunrise ending.
   ========================================= */

#include <gsKit.h>
#include <dmaKit.h>
#include <kernel.h>
#include <libpad.h>
#include <math.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <stdio.h>
#include <string.h>

#include "story.h"
#include "save.h"
#include "sound.h"
#include "play.h"

#define SCREEN_W 640.0f
#define SCREEN_H 448.0f

#define CAM_OFFSET 250.0f

#define AREA_RIVER 2

#define RIVER_LEFT   1180.0f
#define RIVER_RIGHT  1420.0f
#define RIVER_BED    392.0f
#define WATER_Y      366.0f
#define BRIDGE_LEFT  1180.0f
#define BRIDGE_RIGHT 1376.0f
#define BRIDGE_Y     348.0f

#define Z_BACK  1
#define Z_HUD   2

/* =========================================
   SMALL DRAW HELPERS
   ========================================= */

static void rect(
    GSGLOBAL *gs,
    float x1, float y1,
    float x2, float y2,
    u64 color
) {
    gsKit_prim_sprite(gs, x1, y1, x2, y2, Z_BACK, color);
}

static void tri(
    GSGLOBAL *gs,
    float x1, float y1,
    float x2, float y2,
    float x3, float y3,
    u64 color
) {
    gsKit_prim_triangle_3d(
        gs,
        x1, y1, Z_BACK,
        x2, y2, Z_BACK,
        x3, y3, Z_BACK,
        color
    );
}

static void line(
    GSGLOBAL *gs,
    float x1, float y1,
    float x2, float y2,
    u64 color
) {
    gsKit_prim_line_3d(
        gs,
        x1, y1, Z_BACK,
        x2, y2, Z_BACK,
        color
    );
}

static u64 rgb(int r, int g, int b)
{
    if(r < 0) r = 0;
    if(r > 255) r = 255;
    if(g < 0) g = 0;
    if(g > 255) g = 255;
    if(b < 0) b = 0;
    if(b > 255) b = 255;

    return GS_SETREG_RGBAQ(r, g, b, 0x80, 0);
}

static u64 rgbs(int r, int g, int b, int alpha)
{
    if(alpha < 0) alpha = 0;
    if(alpha > 0x80) alpha = 0x80;
    if(r < 0) r = 0;
    if(r > 255) r = 255;
    if(g < 0) g = 0;
    if(g > 255) g = 255;
    if(b < 0) b = 0;
    if(b > 255) b = 255;

    return GS_SETREG_RGBAQ(r, g, b, alpha, 0);
}

static float clampf(float v, float lo, float hi)
{
    if(v < lo) return lo;
    if(v > hi) return hi;

    return v;
}

static float lerpf(float a, float b, float t)
{
    return a + (b - a) * t;
}

/* =========================================
   5x7 BITMAP FONT
   ========================================= */

typedef struct {
    char c;
    const char *rows[7];
} Glyph;

static const Glyph font_glyphs[] = {
    {'A', {".###.","#...#","#...#","#####","#...#","#...#","#...#"}},
    {'B', {"####.","#...#","#...#","####.","#...#","#...#","####."}},
    {'C', {".###.","#...#","#....","#....","#....","#...#",".###."}},
    {'D', {"####.","#...#","#...#","#...#","#...#","#...#","####."}},
    {'E', {"#####","#....","#....","####.","#....","#....","#####"}},
    {'F', {"#####","#....","#....","####.","#....","#....","#...."}},
    {'G', {".###.","#...#","#....","#.###","#...#","#...#",".###."}},
    {'H', {"#...#","#...#","#...#","#####","#...#","#...#","#...#"}},
    {'I', {"#####","..#..","..#..","..#..","..#..","..#..","#####"}},
    {'J', {"..###","...#.","...#.","...#.","...#.","#..#.",".##.."}},
    {'K', {"#...#","#..#.","#.#..","##...","#.#..","#..#.","#...#"}},
    {'L', {"#....","#....","#....","#....","#....","#....","#####"}},
    {'M', {"#...#","##.##","#.#.#","#...#","#...#","#...#","#...#"}},
    {'N', {"#...#","##..#","#.#.#","#..##","#...#","#...#","#...#"}},
    {'O', {".###.","#...#","#...#","#...#","#...#","#...#",".###."}},
    {'P', {"####.","#...#","#...#","####.","#....","#....","#...."}},
    {'Q', {".###.","#...#","#...#","#...#","#.#.#","#..#.",".##.#"}},
    {'R', {"####.","#...#","#...#","####.","#.#..","#..#.","#...#"}},
    {'S', {".###.","#...#","#....",".###.","....#","#...#",".###."}},
    {'T', {"#####","..#..","..#..","..#..","..#..","..#..","..#.."}},
    {'U', {"#...#","#...#","#...#","#...#","#...#","#...#",".###."}},
    {'V', {"#...#","#...#","#...#","#...#","#...#",".#.#.","..#.."}},
    {'W', {"#...#","#...#","#...#","#...#","#.#.#","##.##","#...#"}},
    {'X', {"#...#","#...#",".#.#.","..#..",".#.#.","#...#","#...#"}},
    {'Y', {"#...#","#...#",".#.#.","..#..","..#..","..#..","..#.."}},
    {'Z', {"#####","....#","...#.","..#..",".#...","#....","#####"}},
    {'0', {".###.","#...#","#..##","#.#.#","##..#","#...#",".###."}},
    {'1', {"..#..",".##..","..#..","..#..","..#..","..#..",".###."}},
    {'2', {".###.","#...#","....#","...#.","..#..",".#...","#####"}},
    {'3', {"#####","...#.","..#..","...#.","....#","#...#",".###."}},
    {'4', {"...#.","..##.",".#.#.","#..#.","#####","...#.","...#."}},
    {'5', {"#####","#....","####.","....#","....#","#...#",".###."}},
    {'6', {"..##.",".#...","#....","####.","#...#","#...#",".###."}},
    {'7', {"#####","....#","...#.","..#..",".#...",".#...",".#..."}},
    {'8', {".###.","#...#","#...#",".###.","#...#","#...#",".###."}},
    {'9', {".###.","#...#","#...#",".####","....#","...#.",".##.."}},
    {'/', {"....#","....#","...#.","..#..",".#...","#....","#...."}},
    {':', {".....","..#..","..#..",".....","..#..","..#..","....."}},
    {'.', {".....",".....",".....",".....",".....","..#..","..#.."}},
    {',', {".....",".....",".....",".....",".....","..#..",".#..."}},
    {'-', {".....",".....",".....","#####",".....",".....","....."}},
    {'!', {"..#..","..#..","..#..","..#..","..#..",".....","..#.."}},
    {'?', {".###.","#...#","....#","...#.","..#..",".....","..#.."}},
    {'+', {".....","..#..","..#..","#####","..#..","..#..","....."}},
    {' ', {".....",".....",".....",".....",".....",".....","....."}}
};

static const Glyph *find_glyph(char c)
{
    int count = (int)(sizeof(font_glyphs) / sizeof(font_glyphs[0]));

    for(int i=0; i<count; i++) {
        if(font_glyphs[i].c == c)
            return &font_glyphs[i];
    }

    return &font_glyphs[count-1];
}

static float text_width(const char *text, float scale)
{
    int len = (int)strlen(text);

    if(len <= 0)
        return 0.0f;

    return (float)len * 6.0f * scale - scale;
}

static void draw_text(
    GSGLOBAL *gs,
    const char *text,
    float x,
    float y,
    float scale,
    u64 color
) {
    float cx = x;

    for(int i=0; text[i] != '\0'; i++) {
        const Glyph *g = find_glyph(text[i]);

        for(int row=0; row<7; row++) {
            for(int col=0; col<5; col++) {
                if(g->rows[row][col] != '#')
                    continue;

                float gx = cx + (float)col * scale;
                float gy = y + (float)row * scale;

                rect(gs, gx, gy, gx + scale, gy + scale, color);
            }
        }

        cx += 6.0f * scale;
    }
}

static void draw_text_center(
    GSGLOBAL *gs,
    const char *text,
    float y,
    float scale,
    u64 color
) {
    float w = text_width(text, scale);

    draw_text(gs, text, (SCREEN_W - w) * 0.5f, y, scale, color);
}

/* Word wrap: split at spaces into up to max_lines lines */
static int draw_text_wrap(
    GSGLOBAL *gs,
    const char *text,
    float x,
    float y,
    float scale,
    float max_w,
    u64 color,
    int max_lines
) {
    char word[64];
    char linebuf[160];

    int wi = 0;
    int li = 0;
    int lines = 1;

    linebuf[0] = '\0';

    for(int i=0; ; i++) {
        char c = text[i];

        if(c != ' ' && c != '\0' && wi < 63) {
            word[wi++] = c;
            continue;
        }

        word[wi] = '\0';

        if(wi > 0) {
            char test[240];

            if(li == 0)
                snprintf(test, sizeof(test), "%s", word);
            else
                snprintf(test, sizeof(test), "%s %s", linebuf, word);

            if(text_width(test, scale) > max_w && li > 0) {
                draw_text(gs, linebuf, x, y + (float)(lines - 1) * (9.0f * scale),
                          scale, color);
                lines++;

                if(lines > max_lines)
                    return lines;

                snprintf(linebuf, sizeof(linebuf), "%s", word);
                li = (int)strlen(linebuf);
            }
            else {
                snprintf(linebuf, sizeof(linebuf), "%s", test);
                li = (int)strlen(linebuf);
            }

            wi = 0;
        }

        if(c == '\0')
            break;
    }

    if(li > 0 && lines <= max_lines)
        draw_text(gs, linebuf, x, y + (float)(lines - 1) * (9.0f * scale),
                  scale, color);

    return lines;
}

/* =========================================
   STATE
   ========================================= */

enum {
    GAME_PLAY = 0,
    GAME_WON = 1,     /* caught by the river */
    GAME_ENDING = 2,
    GAME_TITLE = 3,
    GAME_JOURNAL = 4
};

static int game_state = GAME_PLAY;
static float state_timer = 0.0f;
static float hint_timer = 240.0f;

/* Measured play time, counted in frames at 60 a second. */
static unsigned int play_frames = 0;
static int autosave_timer = 0;

static int title_choice = 1;
static int title_has_save = 0;
static int boot_save_state = SAVE_STATE_NONE;
static SaveData boot_save;
static int up_prev = 0;
static int down_prev = 0;
static int start_prev = 0;
static int select_prev = 0;
static int move_prev = 0;

/* Frames until the next footstep */
static int step_timer = 0;

/* Set when a card write failed: autosave stops until START tries again. */
static int save_broken = 0;
static int pending_save = 0;

/* Options: kept in the save file */
static int opt_sound = 1;
static int opt_rumble = 1;

/* Rumble pulses */
static int rumble_timer = 0;
static int rumble_small = 0;
static int rumble_large = 0;
static int last_done_count = 0;

static float player_x = 90.0f;
static float player_y = 0.0f;
static float player_vy = 0.0f;
static int player_on_ground = 0;
static int player_facing = 1;
static int player_running = 0;
static int player_moving = 0;
static float walk_anim = 0.0f;
static float water_time = 0.0f;
static float scarf_time = 0.0f;

static int cur_area = 0;
static float camera_x = 0.0f;
static float world_time = 0.0f;

static int gate_locked_flash = 0;

/* Jumping and waiting */
static int air_jumps = 0;
static int coyote = 0;
static int rest_done = 0;

/* Dash and gloom */
static int dash_prev = 0;
static int dash_timer = 0;
static int dash_cool = 0;
static int dash_air = 1;
static int hurt_timer = 0;

/* PS2 controller */
static unsigned char padBuf[256] __attribute__((aligned(64)));
static struct padButtonStatus pad;
static int pad_ready = 0;
static int analog_requested = 0;
static int cross_prev = 0;
static int circle_prev = 0;

/* =========================================
   AREA AND TIME HELPERS
   ========================================= */

static float area_width(void)
{
    return story_area_info(cur_area)->width;
}

static int area_river(void)
{
    return story_area_info(cur_area)->river;
}

static int area_palette(void)
{
    return story_area_info(cur_area)->palette;
}

/* 0 = night, 1 = day. Used for light and colour. */
static float daylight(void)
{
    int m = story_minutes();
    float t = (float)m / 60.0f;

    if(t < 5.0f)  return 0.0f;
    if(t < 7.0f)  return (t - 5.0f) / 2.0f;
    if(t < 17.0f) return 1.0f;
    if(t < 19.0f) return 1.0f - (t - 17.0f) / 2.0f;

    return 0.0f;
}

static int is_dusk(void)
{
    int t = story_minutes() / 60;
    return t >= 16 && t < 19;
}

static int is_dawn(void)
{
    int t = story_minutes() / 60;
    return t >= 5 && t < 8;
}

/* =========================================
   WORLD TERRAIN
   ========================================= */

static float ground_y(float x)
{
    float seed = (float)cur_area * 1.31f;
    float amp = (cur_area == 3) ? 30.0f : 20.0f;

    return 356.0f +
        sinf(x * 0.0023f + seed) * amp +
        sinf(x * 0.0087f + seed * 2.0f) * 7.0f;
}

static int over_river(float x)
{
    return area_river() && x > RIVER_LEFT && x < RIVER_RIGHT;
}

static float support_y(float x)
{
    if(over_river(x)) {
        if(x > BRIDGE_LEFT && x < BRIDGE_RIGHT)
            return BRIDGE_Y;

        return RIVER_BED;
    }

    if(area_river() && x >= RIVER_RIGHT && x < RIVER_RIGHT + 36.0f) {
        float t = (x - RIVER_RIGHT) / 36.0f;

        return RIVER_BED + (ground_y(x) - RIVER_BED) * t;
    }

    return ground_y(x);
}

/* =========================================
   SKY
   ========================================= */

static void draw_sky(GSGLOBAL *gs)
{
    int bands = 28;
    float sky_bottom = 430.0f;

    float light = daylight();
    float dusk = is_dusk() ? 1.0f : 0.0f;
    float dawn = is_dawn() ? 1.0f : 0.0f;

    int top_r = (int)lerpf(14, 74, light);
    int top_g = (int)lerpf(24, 132, light);
    int top_b = (int)lerpf(58, 178, light);

    int bot_r = (int)lerpf(30, 196, light);
    int bot_g = (int)lerpf(40, 194, light);
    int bot_b = (int)lerpf(76, 170, light);

    if(dusk) {
        bot_r = (int)lerpf((float)bot_r, 246.0f, 0.72f);
        bot_g = (int)lerpf((float)bot_g, 158.0f, 0.60f);
        bot_b = (int)lerpf((float)bot_b, 132.0f, 0.55f);
    }

    if(dawn) {
        bot_r = (int)lerpf((float)bot_r, 238.0f, 0.55f);
        bot_g = (int)lerpf((float)bot_g, 200.0f, 0.50f);
        bot_b = (int)lerpf((float)bot_b, 168.0f, 0.40f);
    }

    for(int i=0; i<bands; i++) {
        float t = (float)i / (float)(bands - 1);

        rect(
            gs,
            0.0f, (float)i * sky_bottom / bands,
            SCREEN_W, (float)(i + 1) * sky_bottom / bands,
            rgb(
                (int)lerpf((float)top_r, (float)bot_r, t),
                (int)lerpf((float)top_g, (float)bot_g, t),
                (int)lerpf((float)top_b, (float)bot_b, t)
            )
        );
    }
}

static void draw_disc(
    GSGLOBAL *gs,
    float cx,
    float cy,
    float radius,
    u64 color
) {
    for(float dy = -radius; dy <= radius; dy += 1.0f) {
        float span = sqrtf(radius * radius - dy * dy);

        rect(gs, cx - span, cy + dy, cx + span, cy + dy + 1.0f, color);
    }
}

static void draw_stars(GSGLOBAL *gs)
{
    if(daylight() > 0.45f)
        return;

    int alpha = (int)(0x70 * (1.0f - daylight()));

    for(int i=0; i<52; i++) {
        float x = fmodf((float)i * 137.0f + 31.0f, SCREEN_W);
        float y = fmodf((float)i * 61.0f + 12.0f, 250.0f);
        float tw = 0.6f + sinf(world_time * 0.06f + (float)i) * 0.4f;

        rect(gs, x, y, x + 2.0f * tw, y + 2.0f * tw,
             rgbs(250, 246, 220, alpha));
    }
}

static void draw_sun(GSGLOBAL *gs)
{
    if(daylight() < 0.25f)
        return;

    float light = daylight();

    /* Sun moves across the sky with the clock */
    float m = (float)story_minutes();
    float t = clampf((m - 300.0f) / 780.0f, 0.0f, 1.0f);

    float cx = lerpf(120.0f, 540.0f, t);
    float cy = 210.0f - sinf(t * 3.14159f) * 96.0f;

    u64 core = rgb(255, 250, 224);

    draw_disc(gs, cx, cy, 84.0f, rgbs(255, 214, 140, (int)(0x0C * light)));
    draw_disc(gs, cx, cy, 62.0f, rgbs(255, 232, 168, (int)(0x14 * light)));
    draw_disc(gs, cx, cy, 42.0f, rgbs(255, 244, 198, (int)(0x24 * light)));
    draw_disc(gs, cx, cy, 26.0f, core);
}

static void draw_moon(GSGLOBAL *gs)
{
    float dark = 1.0f - daylight();

    if(dark < 0.3f)
        return;

    float cx = 300.0f;
    float cy = 150.0f;

    draw_disc(gs, cx, cy, 46.0f, rgbs(220, 228, 250, (int)(0x14 * dark)));
    draw_disc(gs, cx, cy, 22.0f, rgbs(238, 242, 252, (int)(0x60 * dark)));
    draw_disc(gs, cx, cy, 18.0f, rgbs(246, 248, 255, (int)(0x70 * dark)));
}

static void draw_cloud(GSGLOBAL *gs, float x, float y, float s, u64 color)
{
    rect(gs, x - 34.0f*s, y - 8.0f*s, x + 34.0f*s, y + 8.0f*s, color);
    rect(gs, x - 24.0f*s, y - 16.0f*s, x + 18.0f*s, y + 2.0f*s, color);
    rect(gs, x + 2.0f*s, y - 13.0f*s, x + 30.0f*s, y + 1.0f*s, color);
    rect(gs, x - 44.0f*s, y - 2.0f*s, x - 26.0f*s, y + 8.0f*s, color);
}

static void draw_clouds(GSGLOBAL *gs)
{
    u64 cloud = rgbs(252, 244, 238, 0x58);

    for(int i=0; i<7; i++) {
        float base = (float)i * 520.0f + world_time * 0.10f;
        float x = fmodf(base - camera_x * 0.15f, 2800.0f);

        if(x < -160.0f)
            x += 2800.0f;

        if(x > SCREEN_W + 160.0f)
            continue;

        draw_cloud(
            gs,
            x,
            50.0f + (float)(i % 3) * 36.0f,
            0.75f + (float)(i % 2) * 0.35f,
            cloud
        );
    }
}

static void draw_mountains(GSGLOBAL *gs)
{
    int pal = area_palette();

    int r1 = 96,  g1 = 118, b1 = 150;
    int r2 = 120, g2 = 140, b2 = 168;

    if(pal == 1) { r1 = 88;  g1 = 130; b1 = 116; r2 = 108; g2 = 152; b2 = 134; }
    if(pal == 2) { r1 = 84;  g1 = 120; b1 = 150; r2 = 106; g2 = 146; b2 = 176; }
    if(pal == 3) { r1 = 108; g1 = 116; b1 = 148; r2 = 132; g2 = 140; b2 = 168; }
    if(pal == 4) { r1 = 128; g1 = 100; b1 = 132; r2 = 156; g2 = 122; b2 = 148; }

    float dark = 1.0f - daylight() * 0.55f;

    u64 far  = rgbs((int)(r1 * dark), (int)(g1 * dark), (int)(b1 * dark), 0x80);
    u64 far2 = rgbs((int)(r2 * dark), (int)(g2 * dark), (int)(b2 * dark), 0x80);
    u64 snow = rgbs(238, 244, 250, (int)(0x50 + 0x30 * daylight()));

    for(int i=0; i<9; i++) {
        float bx = (float)i * 220.0f - fmodf(camera_x * 0.22f, 220.0f);
        float h = 120.0f + (float)((i * 37) % 60);
        float base = 300.0f;

        tri(gs, bx - 130.0f, base, bx + 130.0f, base, bx, base - h, far);

        tri(gs,
            bx - 30.0f, base - h + 30.0f,
            bx + 30.0f, base - h + 30.0f,
            bx, base - h,
            snow);
    }

    for(int i=0; i<8; i++) {
        float bx = (float)i * 260.0f - fmodf(camera_x * 0.32f, 260.0f);
        float h = 90.0f + (float)((i * 53) % 50);

        tri(gs, bx - 150.0f, 336.0f, bx + 150.0f, 336.0f, bx, 336.0f - h, far2);
    }
}

/* =========================================
   HILLS AND GROUND
   ========================================= */

static void draw_hills(GSGLOBAL *gs)
{
    int pal = area_palette();
    float dark = 0.42f + daylight() * 0.58f;

    int r1 = 92,  g1 = 138, b1 = 96;
    int r2 = 76,  g2 = 122, b2 = 86;

    if(pal == 1) { r1 = 82;  g1 = 146; b1 = 96;  r2 = 66; g2 = 126; b2 = 84; }
    if(pal == 2) { r1 = 88;  g1 = 132; b1 = 104; r2 = 70; g2 = 112; b2 = 92; }
    if(pal == 3) { r1 = 96;  g1 = 126; b1 = 114; r2 = 78; g2 = 104; b2 = 100; }
    if(pal == 4) { r1 = 118; g1 = 110; b1 = 118; r2 = 96; g2 = 86; b2 = 100; }

    for(int layer=0; layer<2; layer++) {
        float parallax = (layer == 0) ? 0.5f : 0.72f;
        float offset = camera_x * parallax;
        float base = (layer == 0) ? 318.0f : 336.0f;
        float amp = (layer == 0) ? 22.0f : 16.0f;

        u64 color = (layer == 0)
            ? rgbs((int)(r1 * dark), (int)(g1 * dark), (int)(b1 * dark), 0x80)
            : rgbs((int)(r2 * dark), (int)(g2 * dark), (int)(b2 * dark), 0x80);

        for(float x=0.0f; x<SCREEN_W; x+=24.0f) {
            float wx = offset + x;
            float top = base + sinf(wx * 0.004f) * amp + sinf(wx * 0.011f) * 6.0f;

            rect(gs, x, top, x + 25.0f, 448.0f, color);
        }
    }
}

static void draw_ground(GSGLOBAL *gs)
{
    int pal = area_palette();
    float dark = 0.42f + daylight() * 0.58f;

    int gr = 112, gg = 176, gb = 96;
    int mr = 88,  mg = 146, mb = 80;
    int sr = 92,  sg = 68,  sb = 48;

    if(pal == 1) { gr = 104; gg = 182; gb = 104; mr = 82; mg = 152; mb = 90; }
    if(pal == 2) { gr = 118; gg = 168; gb = 96;  mr = 94; mg = 140; mb = 80; }
    if(pal == 3) { gr = 122; gg = 164; gb = 118; mr = 98; mg = 134; mb = 100;
                   sr = 96; sg = 88; sb = 74; }
    if(pal == 4) { gr = 140; gg = 150; gb = 108; mr = 112; mg = 118; mb = 88;
                   sr = 104; sg = 78; sb = 70; }

    u64 grass_top = rgbs((int)(gr * dark), (int)(gg * dark), (int)(gb * dark), 0x80);
    u64 grass_mid = rgbs((int)(mr * dark), (int)(mg * dark), (int)(mb * dark), 0x80);
    u64 soil = rgbs((int)(sr * dark), (int)(sg * dark), (int)(sb * dark), 0x80);
    u64 soil_dark = rgbs((int)(sr * dark * 0.7f), (int)(sg * dark * 0.7f),
                         (int)(sb * dark * 0.7f), 0x80);

    for(float x=0.0f; x<SCREEN_W; x+=10.0f) {
        float wx = camera_x + x;
        float top = support_y(wx);

        if(!over_river(wx) && top < 440.0f) {
            rect(gs, x, top, x + 11.0f, top + 7.0f, grass_top);
            rect(gs, x, top + 7.0f, x + 11.0f, top + 16.0f, grass_mid);
        }

        float soil_top = over_river(wx) ? RIVER_BED : top + 16.0f;

        if(soil_top < 448.0f) {
            rect(gs, x, soil_top, x + 11.0f, 410.0f, soil);
            rect(gs, x, 410.0f, x + 11.0f, 448.0f, soil_dark);
        }
    }
}

static void draw_river(GSGLOBAL *gs)
{
    if(!area_river())
        return;

    float left = RIVER_LEFT - camera_x;
    float right = RIVER_RIGHT - camera_x;

    if(right < 0.0f || left > SCREEN_W)
        return;

    float dark = 0.55f + daylight() * 0.45f;

    u64 water = rgbs((int)(48 * dark), (int)(116 * dark), (int)(148 * dark), 0x80);
    u64 water_light = rgbs(120, 190, 208, (int)(0x40 + 0x40 * daylight()));
    u64 bank = rgbs((int)(78 * dark), (int)(112 * dark), (int)(70 * dark), 0x80);

    rect(gs, left - 16.0f, RIVER_BED - 10.0f, left + 4.0f, 448.0f, bank);
    rect(gs, right - 4.0f, RIVER_BED - 10.0f, right + 16.0f, 448.0f, bank);

    rect(gs, left, WATER_Y, right, RIVER_BED + 6.0f, water);

    for(int i=0; i<9; i++) {
        float y = WATER_Y + 3.0f + (float)i * 2.4f;
        float shift = sinf(world_time * 0.08f + (float)i) * 6.0f;

        line(gs, left + 10.0f + shift, y, right - 18.0f + shift, y, water_light);
    }

    /* Sun glitter on the water */
    for(int i=0; i<6; i++) {
        float y = WATER_Y + 4.0f + (float)i * 3.4f;
        float w = 18.0f + sinf(world_time * 0.12f + (float)i * 1.7f) * 10.0f;
        float x = left + 120.0f + sinf(world_time * 0.05f + (float)i) * 40.0f;

        rect(gs, x, y, x + w, y + 1.5f, rgbs(255, 248, 210, 0x30));
    }
}

static void draw_bridge(GSGLOBAL *gs)
{
    if(!area_river())
        return;

    float left = BRIDGE_LEFT - camera_x;
    float right = BRIDGE_RIGHT - camera_x;

    if(right < -40.0f || left > SCREEN_W + 40.0f)
        return;

    float dark = 0.45f + daylight() * 0.55f;

    u64 wood = rgbs((int)(156 * dark), (int)(112 * dark), (int)(68 * dark), 0x80);
    u64 wood_light = rgbs((int)(186 * dark), (int)(146 * dark), (int)(96 * dark), 0x80);
    u64 wood_dark = rgbs((int)(96 * dark), (int)(64 * dark), (int)(38 * dark), 0x80);
    u64 rail = rgbs((int)(120 * dark), (int)(82 * dark), (int)(48 * dark), 0x80);

    /* Deck, drawn thick so it reads as a walkway, not a fence */
    rect(gs, left - 18.0f, BRIDGE_Y, right, BRIDGE_Y + 13.0f, wood);
    rect(gs, left - 18.0f, BRIDGE_Y, right, BRIDGE_Y + 3.0f, wood_light);

    for(float x=left-18.0f; x<right; x+=16.0f)
        rect(gs, x, BRIDGE_Y + 3.0f, x + 2.0f, BRIDGE_Y + 13.0f, wood_dark);

    /* Posts down into the water */
    for(float x=left+30.0f; x<right-10.0f; x+=54.0f)
        rect(gs, x, BRIDGE_Y + 11.0f, x + 5.0f, RIVER_BED + 6.0f, wood_dark);

    /* Left rail and the top beam. The far end stops, it is broken. */
    rect(gs, left, BRIDGE_Y - 28.0f, left + 5.0f, BRIDGE_Y + 13.0f, rail);
    rect(gs, left, BRIDGE_Y - 28.0f, right - 10.0f, BRIDGE_Y - 21.0f, rail);

    for(float x=left+20.0f; x<right-40.0f; x+=26.0f)
        rect(gs, x, BRIDGE_Y - 28.0f, x + 4.0f, BRIDGE_Y, rail);

    /* Splintered planks at the broken end */
    tri(gs, right - 12.0f, BRIDGE_Y, right, BRIDGE_Y, right - 4.0f, BRIDGE_Y + 16.0f, wood_dark);
}

/* =========================================
   PLANTS
   ========================================= */

static void draw_tree(
    GSGLOBAL *gs,
    float x,
    float base_y,
    float scale,
    int pal
) {
    float dark = 0.42f + daylight() * 0.58f;
    float sway = sinf(world_time * 0.02f + x * 0.01f) * 2.5f * scale;

    /* Wider or narrower crowns so the tree line is not a copy */
    float wf = 0.82f + 0.30f * sinf(x * 0.021f + 1.3f);

    u64 trunk = rgbs((int)(96 * dark), (int)(66 * dark), (int)(42 * dark), 0x80);
    u64 leaf1 = rgbs((int)(64 * dark), (int)(138 * dark), (int)(76 * dark), 0x80);
    u64 leaf2 = rgbs((int)(48 * dark), (int)(116 * dark), (int)(66 * dark), 0x80);
    u64 leaf3 = rgbs((int)(82 * dark), (int)(158 * dark), (int)(88 * dark), 0x80);

    if(pal == 3) {
        leaf1 = rgbs((int)(70 * dark), (int)(124 * dark), (int)(104 * dark), 0x80);
        leaf2 = rgbs((int)(54 * dark), (int)(104 * dark), (int)(90 * dark), 0x80);
        leaf3 = rgbs((int)(90 * dark), (int)(146 * dark), (int)(118 * dark), 0x80);
    }

    if(pal == 4) {
        leaf1 = rgbs((int)(126 * dark), (int)(112 * dark), (int)(78 * dark), 0x80);
        leaf2 = rgbs((int)(104 * dark), (int)(90 * dark), (int)(62 * dark), 0x80);
        leaf3 = rgbs((int)(150 * dark), (int)(134 * dark), (int)(92 * dark), 0x80);
    }

    rect(gs, x - 5.0f*scale, base_y - 58.0f*scale,
         x + 5.0f*scale, base_y, trunk);

    tri(gs,
        x - 42.0f*scale*wf + sway, base_y - 52.0f*scale,
        x + 42.0f*scale*wf + sway, base_y - 52.0f*scale,
        x + sway, base_y - 128.0f*scale,
        leaf2);

    tri(gs,
        x - 34.0f*scale*wf + sway, base_y - 82.0f*scale,
        x + 34.0f*scale*wf + sway, base_y - 82.0f*scale,
        x + sway, base_y - 146.0f*scale,
        leaf1);

    tri(gs,
        x - 22.0f*scale*wf + sway, base_y - 108.0f*scale,
        x + 22.0f*scale*wf + sway, base_y - 108.0f*scale,
        x + sway, base_y - 160.0f*scale,
        leaf3);
}

static void draw_bamboo(GSGLOBAL *gs, float x, float base_y, float h)
{
    float dark = 0.6f + daylight() * 0.4f;
    float sway = sinf(world_time * 0.03f + x * 0.02f) * 3.0f;

    u64 stalk = rgbs((int)(132 * dark), (int)(164 * dark), (int)(86 * dark), 0x80);
    u64 joint = rgbs((int)(104 * dark), (int)(132 * dark), (int)(70 * dark), 0x80);
    u64 leaf = rgbs((int)(96 * dark), (int)(158 * dark), (int)(92 * dark), 0x80);

    rect(gs, x - 2.5f + sway * 0.4f, base_y - h, x + 2.5f + sway * 0.4f, base_y, stalk);

    for(float y = base_y - 20.0f; y > base_y - h; y -= 34.0f)
        rect(gs, x - 3.0f, y, x + 3.0f, y + 2.0f, joint);

    for(int i=0; i<4; i++) {
        float y = base_y - h * 0.45f - (float)i * h * 0.13f;
        float w = 16.0f - (float)i * 2.0f;

        tri(gs, x + 2.0f, y, x + 2.0f + w, y - 6.0f, x + 2.0f, y + 6.0f, leaf);
        tri(gs, x - 2.0f, y, x - 2.0f - w, y - 6.0f, x - 2.0f, y + 6.0f, leaf);
    }
}

static void draw_trees(GSGLOBAL *gs)
{
    int pal = area_palette();
    float width = area_width();

    int far_count = 10;

    for(int i=0; i<far_count; i++) {
        float wx = (float)i * (width / (float)far_count) + 60.0f;
        float sx = wx - camera_x * 0.85f;

        if(sx < -140.0f || sx > SCREEN_W + 140.0f)
            continue;

        draw_tree(gs, sx, ground_y(wx + camera_x * 0.15f), 0.62f, pal);
    }

    for(int i=0; i<12; i++) {
        float wx = (float)i * (width / 12.0f) + 20.0f;
        float sx = wx - camera_x;

        if(sx < -180.0f || sx > SCREEN_W + 180.0f)
            continue;

        if(pal == 1) {
            float base = ground_y(wx);
            float h = 190.0f + (float)((i * 31) % 90);

            draw_bamboo(gs, sx - 11.0f, base, h * 0.92f);
            draw_bamboo(gs, sx + 12.0f, base, h * 0.84f);
            draw_bamboo(gs, sx, base, h);
        }
        else {
            draw_tree(gs, sx, ground_y(wx), 1.0f, pal);
        }
    }

    /* Foreground grass blades */
    float dark = 0.5f + daylight() * 0.5f;

    for(int i=0; i<24; i++) {
        float wx = (float)i * 90.0f + 30.0f;
        float sx = wx - camera_x * 1.15f;

        if(sx < -40.0f || sx > SCREEN_W + 40.0f)
            continue;

        float h = 16.0f + (float)((i * 17) % 12);
        float sway = sinf(world_time * 0.05f + (float)i) * 3.0f;

        line(gs, sx, 448.0f, sx + sway, 448.0f - h,
             rgbs((int)(54 * dark), (int)(96 * dark), (int)(56 * dark), 0x80));
    }
}

static void draw_flowers(GSGLOBAL *gs)
{
    float dark = 0.6f + daylight() * 0.4f;

    const u64 pink = rgbs((int)(240 * dark), (int)(158 * dark), (int)(186 * dark), 0x80);
    const u64 white = rgbs((int)(246 * dark), (int)(240 * dark), (int)(222 * dark), 0x80);
    const u64 yellow = rgbs((int)(248 * dark), (int)(214 * dark), (int)(96 * dark), 0x80);
    const u64 stem = rgbs((int)(70 * dark), (int)(130 * dark), (int)(70 * dark), 0x80);

    for(int i=0; i<78; i++) {
        float wx = (float)i * 46.0f + (float)((i * 29) % 31);
        float sx = wx - camera_x;

        if(sx < -10.0f || sx > SCREEN_W + 10.0f)
            continue;

        if(over_river(wx))
            continue;

        float gy = support_y(wx);
        float y = gy - 4.0f - (float)((i * 13) % 5);

        u64 color = (i % 3 == 0) ? pink : ((i % 3 == 1) ? white : yellow);

        rect(gs, sx, y, sx + 5.0f, y + 5.0f, color);
        rect(gs, sx + 2.0f, y + 2.0f, sx + 3.0f, y + 3.0f,
             rgbs(255, 250, 220, 0x50));
        rect(gs, sx + 1.0f, y + 5.0f, sx + 3.0f, y + 11.0f, stem);
    }
}

static void draw_mist(GSGLOBAL *gs)
{
    if(area_palette() != 3)
        return;

    for(int i=0; i<5; i++) {
        float y = 250.0f + (float)i * 26.0f +
                  sinf(world_time * 0.01f + (float)i) * 5.0f;
        float shift = sinf(world_time * 0.006f + (float)i * 1.3f) * 40.0f;

        rect(gs, -40.0f + shift, y, SCREEN_W + 40.0f + shift, y + 14.0f,
             rgbs(226, 234, 240, 0x14));
    }
}

/* =========================================
   BUILDINGS
   ========================================= */

static void draw_hut(GSGLOBAL *gs, float wx, float scale)
{
    float sx = wx - camera_x;

    if(sx < -160.0f || sx > SCREEN_W + 160.0f)
        return;

    float base = ground_y(wx);
    float dark = 0.55f + daylight() * 0.45f;

    u64 wall = rgbs((int)(196 * dark), (int)(176 * dark), (int)(140 * dark), 0x80);
    u64 roof = rgbs((int)(118 * dark), (int)(82 * dark), (int)(60 * dark), 0x80);
    u64 post = rgbs((int)(96 * dark), (int)(70 * dark), (int)(48 * dark), 0x80);
    u64 door = rgbs((int)(70 * dark), (int)(52 * dark), (int)(38 * dark), 0x80);

    rect(gs, sx - 52.0f*scale, base - 74.0f*scale,
         sx + 52.0f*scale, base, wall);

    for(float x = -52.0f; x <= 52.0f; x += 26.0f)
        rect(gs, sx + x*scale, base - 74.0f*scale,
             sx + (x + 3.0f)*scale, base, post);

    rect(gs, sx - 26.0f*scale, base - 40.0f*scale,
         sx + 26.0f*scale, base, door);

    tri(gs,
        sx - 68.0f*scale, base - 70.0f*scale,
        sx + 68.0f*scale, base - 70.0f*scale,
        sx, base - 122.0f*scale,
        roof);

    /* Window with a warm light after dark */
    rect(gs, sx + 14.0f*scale, base - 62.0f*scale,
         sx + 34.0f*scale, base - 46.0f*scale, door);

    if(daylight() < 0.45f)
        rect(gs, sx + 16.0f*scale, base - 60.0f*scale,
             sx + 32.0f*scale, base - 48.0f*scale, rgbs(250, 210, 120, 0x60));
}

/* Shrine hall: raised floor, wide roof, lantern pair */
static void draw_shrine(GSGLOBAL *gs, float wx)
{
    float sx = wx - camera_x;

    if(sx < -240.0f || sx > SCREEN_W + 240.0f)
        return;

    float base = ground_y(wx);
    float dark = 0.55f + daylight() * 0.45f;

    u64 stone = rgbs((int)(132 * dark), (int)(130 * dark), (int)(124 * dark), 0x80);
    u64 wood = rgbs((int)(112 * dark), (int)(72 * dark), (int)(52 * dark), 0x80);
    u64 roof = rgbs((int)(64 * dark), (int)(56 * dark), (int)(60 * dark), 0x80);
    u64 wall = rgbs((int)(192 * dark), (int)(172 * dark), (int)(140 * dark), 0x80);
    u64 lamp = rgbs(255, 214, 140, 0x80);

    /* Stone steps */
    for(int i=0; i<3; i++) {
        rect(gs, sx - 96.0f + (float)i * 6.0f, base - (float)i * 6.0f,
             sx + 96.0f - (float)i * 6.0f, base - (float)i * 6.0f + 6.0f, stone);
    }

    /* Platform */
    rect(gs, sx - 90.0f, base - 22.0f, sx + 90.0f, base - 14.0f, wood);

    /* Hall */
    rect(gs, sx - 76.0f, base - 92.0f, sx + 76.0f, base - 22.0f, wall);

    for(float x = -76.0f; x <= 76.0f; x += 25.0f)
        rect(gs, sx + x, base - 92.0f, sx + x + 3.0f, base - 22.0f, wood);

    /* Door and inner shadow */
    rect(gs, sx - 20.0f, base - 62.0f, sx + 20.0f, base - 22.0f,
         rgbs((int)(48 * dark), (int)(36 * dark), (int)(34 * dark), 0x80));

    /* Roof with wide eaves */
    tri(gs, sx - 110.0f, base - 88.0f, sx + 110.0f, base - 88.0f,
        sx, base - 146.0f, roof);
    rect(gs, sx - 112.0f, base - 92.0f, sx + 112.0f, base - 86.0f, roof);

    /* Ridge beam ends */
    rect(gs, sx - 118.0f, base - 94.0f, sx - 108.0f, base - 80.0f, wood);
    rect(gs, sx + 108.0f, base - 94.0f, sx + 118.0f, base - 80.0f, wood);

    /* Hanging lanterns, lit after dark */
    for(int i=0; i<2; i++) {
        float lx = sx + (i == 0 ? -58.0f : 58.0f);
        float ly = base - 84.0f;

        rect(gs, lx - 8.0f, ly, lx + 8.0f, ly + 16.0f,
             daylight() < 0.6f ? lamp : wall);
        rect(gs, lx - 10.0f, ly - 3.0f, lx + 10.0f, ly, wood);

        if(daylight() < 0.6f)
            rect(gs, lx - 18.0f, ly - 8.0f, lx + 18.0f, ly + 24.0f,
                 rgbs(255, 206, 110, 0x16));
    }
}

static void draw_huts(GSGLOBAL *gs)
{
    static const float hut_x[AREA_COUNT] = {
        420.0f, 2150.0f, 760.0f, 2200.0f, 520.0f, 600.0f, 900.0f
    };

    draw_hut(gs, hut_x[cur_area], 0.9f);

    if(cur_area == 0)
        draw_hut(gs, 1520.0f, 0.7f);

    if(cur_area == 3)
        draw_hut(gs, 900.0f, 0.75f);

    if(cur_area == 4)
        draw_shrine(gs, 1100.0f);

    if(cur_area == 5) {
        draw_hut(gs, 1600.0f, 0.75f);
        draw_hut(gs, 2200.0f, 0.6f);
    }

    if(cur_area == 6) {
        draw_hut(gs, 1700.0f, 0.7f);
        draw_shrine(gs, 1120.0f);
    }
}

/* =========================================
   LANDMARKS (GATES)
   ========================================= */

static void draw_landmark(GSGLOBAL *gs, int index)
{
    float wx = (float)story_landmark_x(cur_area, index);
    float sx = wx - camera_x;

    if(sx < -160.0f || sx > SCREEN_W + 160.0f)
        return;

    float base = ground_y(wx);
    float dark = 0.6f + daylight() * 0.4f;
    int done = story_landmark_done(cur_area, index);

    u64 wood = rgbs((int)(148 * dark), (int)(82 * dark), (int)(58 * dark), 0x80);
    u64 wood_dark = rgbs((int)(104 * dark), (int)(54 * dark), (int)(40 * dark), 0x80);
    u64 roof = rgbs((int)(78 * dark), (int)(62 * dark), (int)(50 * dark), 0x80);
    u64 done_c = rgbs(90, 210, 120, 0x80);
    u64 todo_c = rgbs(254, 222, 120, 0x80);

    rect(gs, sx - 52.0f, base - 108.0f, sx - 42.0f, base, wood);
    rect(gs, sx + 42.0f, base - 108.0f, sx + 52.0f, base, wood);
    rect(gs, sx - 66.0f, base - 122.0f, sx + 66.0f, base - 108.0f, wood_dark);
    rect(gs, sx - 58.0f, base - 96.0f, sx + 58.0f, base - 88.0f, wood);
    rect(gs, sx - 74.0f, base - 134.0f, sx + 74.0f, base - 122.0f, roof);

    rect(gs, sx - 6.0f, base - 26.0f, sx + 6.0f, base, wood_dark);
    rect(gs, sx - 12.0f, base - 36.0f, sx + 12.0f, base - 26.0f, wood);

    float bob = sinf(world_time * 0.06f + (float)index) * 4.0f;
    u64 beacon = done ? done_c : todo_c;

    /* Soft glow behind the beacon */
    rect(gs, sx - 18.0f, base - 186.0f + bob, sx + 18.0f, base - 140.0f + bob,
         rgbs(255, 226, 140, done ? 0x14 : 0x24));

    rect(gs, sx - 7.0f, base - 172.0f + bob, sx + 7.0f, base - 148.0f + bob, beacon);

    tri(gs,
        sx - 14.0f, base - 150.0f + bob,
        sx + 14.0f, base - 150.0f + bob,
        sx, base - 138.0f + bob,
        beacon);

    if(!done)
        rect(gs, sx - 2.0f, base - 148.0f + bob, sx + 2.0f, base - 108.0f, beacon);
}

static void draw_landmarks(GSGLOBAL *gs)
{
    for(int i=0; i<AREA_VIEWS; i++)
        draw_landmark(gs, i);
}

/* =========================================
   PROPS
   ========================================= */

static void draw_prop(GSGLOBAL *gs, const PropPose *p)
{
    float sx = p->x - camera_x;

    if(sx < -60.0f || sx > SCREEN_W + 60.0f)
        return;

    float base = ground_y(p->x);
    float dark = 0.6f + daylight() * 0.4f;

    if(p->kind == PROP_HERB) {
        u64 stem = rgbs((int)(74 * dark), (int)(146 * dark), (int)(84 * dark), 0x80);
        u64 leaf = rgbs((int)(120 * dark), (int)(190 * dark), (int)(110 * dark), 0x80);

        rect(gs, sx - 1.0f, base - 18.0f, sx + 1.0f, base, stem);
        tri(gs, sx - 1.0f, base - 14.0f, sx - 12.0f, base - 20.0f,
            sx - 1.0f, base - 6.0f, leaf);
        tri(gs, sx + 1.0f, base - 18.0f, sx + 12.0f, base - 24.0f,
            sx + 1.0f, base - 10.0f, leaf);
        rect(gs, sx - 3.0f, base - 26.0f, sx + 3.0f, base - 20.0f,
             rgbs(226, 244, 180, 0x70));
        return;
    }

    if(p->kind == PROP_LAMP) {
        u64 post = rgbs((int)(92 * dark), (int)(66 * dark), (int)(46 * dark), 0x80);
        u64 stone = rgbs((int)(150 * dark), (int)(148 * dark), (int)(140 * dark), 0x80);

        rect(gs, sx - 3.0f, base - 44.0f, sx + 3.0f, base, post);
        rect(gs, sx - 13.0f, base - 50.0f, sx + 13.0f, base - 34.0f, stone);
        tri(gs, sx - 17.0f, base - 50.0f, sx + 17.0f, base - 50.0f,
            sx, base - 62.0f, stone);

        /* Lit at dusk and night */
        if(daylight() < 0.6f) {
            rect(gs, sx - 9.0f, base - 48.0f, sx + 9.0f, base - 36.0f,
                 rgbs(255, 214, 120, 0x70));
            rect(gs, sx - 16.0f, base - 56.0f, sx + 16.0f, base - 30.0f,
                 rgbs(255, 206, 110, 0x18));
        }

        return;
    }

    /* Flower offering */
    u64 petal = rgbs((int)(246 * dark), (int)(176 * dark), (int)(210 * dark), 0x80);
    u64 stem = rgbs((int)(86 * dark), (int)(150 * dark), (int)(86 * dark), 0x80);

    rect(gs, sx - 1.0f, base - 16.0f, sx + 1.0f, base, stem);
    rect(gs, sx - 6.0f, base - 22.0f, sx + 6.0f, base - 14.0f, petal);
    rect(gs, sx - 3.0f, base - 25.0f, sx + 3.0f, base - 17.0f,
         rgbs(252, 230, 150, 0x80));
}

static void draw_props(GSGLOBAL *gs)
{
    PropPose list[PROP_MAX];
    int count = story_props(cur_area, list);

    for(int i=0; i<count; i++) {
        if(list[i].taken)
            continue;

        draw_prop(gs, &list[i]);
    }
}

/* =========================================
   VILLAGERS
   ========================================= */

static const int villager_rgb[VILLAGER_COUNT][3] = {
    {196, 168, 132}, {128, 150, 96}, {112, 128, 156}, {96, 140, 156},
    {168, 136, 96},  {176, 120, 140}, {140, 116, 92}, {212, 140, 120},
    {108, 132, 120}, {120, 160, 124}, {172, 150, 178}, {186, 118, 96},
    {150, 170, 110}, {196, 150, 100}, {130, 146, 180}, {176, 160, 120}
};

/* =========================================
   2D PIXEL SPRITES
   One 14x22 pixel figure, three leg frames.
   Each pixel is one small rectangle, so the
   walker has a face, hair, a vest and boots.
   ========================================= */

#define SPR_W       14
#define SPR_BODY_H  18
#define SPR_LEGS_H  4
#define SPR_H       (SPR_BODY_H + SPR_LEGS_H)

/* 1 hat  2 skin  3 coat  4 coat dark  5 trousers  6 boots  7 scarf
   8 eye */
static const char *const spr_body[SPR_BODY_H] = {
    "....111111....",
    "...11111111...",
    "..1111111111..",
    "...22222222...",
    "...28222822...",
    "...22222222...",
    "....222222....",
    "...33333333...",
    "..3333333333..",
    ".334444444433.",
    ".332333333233.",
    ".322444444223.",
    ".333333333333.",
    "..3344444433..",
    "..3333333333..",
    "...55555555...",
    "...55555555...",
    "...55555555..."
};

/* standing */
static const char *const spr_legs_idle[SPR_LEGS_H] = {
    "..5555..5555..",
    "..5555..5555..",
    "..6666..6666..",
    "..6666..6666.."
};

/* legs apart: the walker is in the middle of a step */
static const char *const spr_legs_a[SPR_LEGS_H] = {
    "..5555..5555..",
    "..5555..5555..",
    ".6666....6666.",
    ".6666....6666."
};

/* legs together: the walker brings the feet in */
static const char *const spr_legs_b[SPR_LEGS_H] = {
    "....55555.....",
    "....55555.....",
    "....66666.....",
    "....66666....."
};

/* both feet off the ground */
static const char *const spr_legs_jump[SPR_LEGS_H] = {
    "...55555555...",
    "..5555..5555..",
    ".6666....6666.",
    ".666......666."
};

/* Draw the pixel figure. cx is the middle, base is the ground line. */
static void draw_figure(
    GSGLOBAL *gs,
    const char *const *legs,
    float cx,
    float base,
    float scale,
    int flip,
    const u64 *pal
) {
    float left = cx - (float)SPR_W * scale * 0.5f;

    for(int y=0; y<SPR_H; y++) {
        const char *row = (y < SPR_BODY_H) ? spr_body[y] : legs[y - SPR_BODY_H];
        int x = 0;

        while(x < SPR_W) {
            char c = row[x];

            if(c < '1' || c > '8') {
                x++;
                continue;
            }

            int x2 = x + 1;

            while(x2 < SPR_W && row[x2] == c)
                x2++;

            int a = flip ? SPR_W - x2 : x;
            int b = flip ? SPR_W - x : x2;
            float top = base - (float)(SPR_H - y) * scale;

            rect(gs, left + (float)a * scale, top,
                 left + (float)b * scale, top + scale, pal[c - '1']);

            x = x2;
        }
    }
}

static void draw_villager_figure(
    GSGLOBAL *gs,
    float sx,
    float base,
    int color,
    float phase
) {
    float dark = 0.45f + daylight() * 0.55f;
    int r = villager_rgb[color][0];
    int g = villager_rgb[color][1];
    int b = villager_rgb[color][2];
    u64 pal[8];

    pal[0] = rgbs((int)(104 * dark), (int)(82 * dark), (int)(60 * dark), 0x80);
    pal[1] = rgbs((int)(226 * dark), (int)(186 * dark), (int)(148 * dark), 0x80);
    pal[2] = rgbs((int)(r * dark), (int)(g * dark), (int)(b * dark), 0x80);
    pal[3] = rgbs((int)(r * 0.74f * dark), (int)(g * 0.74f * dark),
                  (int)(b * 0.74f * dark), 0x80);
    pal[4] = rgbs((int)(70 * dark), (int)(64 * dark), (int)(58 * dark), 0x80);
    pal[5] = rgbs((int)(58 * dark), (int)(44 * dark), (int)(32 * dark), 0x80);
    pal[6] = rgbs(r < 210 ? r + 34 : 255, g < 210 ? g + 34 : 255,
                  b < 210 ? b + 34 : 255, 0x80);
    pal[7] = rgbs((int)(48 * dark), (int)(40 * dark), (int)(36 * dark), 0x80);

    float bob = sinf(phase * 0.6f) * 0.8f;

    draw_figure(gs, spr_legs_idle, sx, base + bob, 3.1f, 0, pal);
}

static void draw_villagers(GSGLOBAL *gs)
{
    for(int i=0; i<VILLAGER_COUNT; i++) {
        VillagerPose pose;

        if(!story_villager(i, &pose) || !pose.visible)
            continue;

        float sx = pose.x - camera_x;

        if(sx < -80.0f || sx > SCREEN_W + 80.0f)
            continue;

        float base = ground_y(pose.x);

        draw_villager_figure(gs, sx, base, pose.color,
                             world_time * 0.03f + (float)i);

        /* Warm name tag when the walker is close */
        float dist = fabsf(pose.x - player_x);

        if(dist < 190.0f) {
            float w = text_width(pose.name, 1.5f);

            rect(gs, sx - w * 0.5f - 6.0f, base - 100.0f,
                 sx + w * 0.5f + 6.0f, base - 84.0f,
                 rgbs(12, 18, 16, 0x50));

            draw_text(gs, pose.name, sx - w * 0.5f, base - 98.0f, 1.5f,
                      rgbs(248, 246, 236, 0x80));

            if(dist < 120.0f && pose.activity[0] != '\0') {
                float aw = text_width(pose.activity, 1.0f);

                rect(gs, sx - aw * 0.5f - 5.0f, base - 118.0f,
                     sx + aw * 0.5f + 5.0f, base - 107.0f,
                     rgbs(10, 16, 14, 0x60));

                draw_text(gs, pose.activity, sx - aw * 0.5f, base - 116.0f, 1.0f,
                          rgbs(224, 232, 214, 0x80));
            }
        }
    }
}

/* =========================================
   PLAYER
   ========================================= */

static void draw_player(GSGLOBAL *gs)
{
    /* Flicker while the walker cannot be hurt again */
    if(hurt_timer > 0 && ((hurt_timer / 4) & 1))
        return;

    float x = player_x - camera_x;
    float y = player_y;
    float f = (float)player_facing;
    float dark = 0.5f + daylight() * 0.5f;
    u64 pal[8];

    pal[0] = rgbs((int)(214 * dark), (int)(196 * dark), (int)(140 * dark), 0x80);
    pal[1] = rgbs((int)(232 * dark), (int)(190 * dark), (int)(152 * dark), 0x80);
    pal[2] = rgbs((int)(52 * dark), (int)(74 * dark), (int)(108 * dark), 0x80);
    pal[3] = rgbs((int)(36 * dark), (int)(52 * dark), (int)(80 * dark), 0x80);
    pal[4] = rgbs((int)(60 * dark), (int)(56 * dark), (int)(62 * dark), 0x80);
    pal[5] = rgbs((int)(78 * dark), (int)(52 * dark), (int)(34 * dark), 0x80);
    pal[6] = rgbs(232, 148, 120, 0x80);
    pal[7] = rgbs((int)(54 * dark), (int)(44 * dark), (int)(38 * dark), 0x80);

    /* Shadow */
    rect(gs, x - 16.0f, y - 4.0f, x + 16.0f, y + 2.0f,
         rgbs(20, 30, 24, 0x30));

    /* Scarf trail */
    for(int i=0; i<4 + play_valleys_lit(); i++) {
        float wave = sinf(scarf_time + (float)i * 0.8f) * 2.5f;
        float sx = x - f * (15.0f + (float)i * 6.0f);
        float sy = y - 68.0f + (float)i * 1.5f + wave;

        rect(gs, sx - 3.0f, sy, sx + 3.0f, sy + 5.0f, pal[6]);
    }

    /* Standing, walking and jumping frames */
    const char *const *legs = spr_legs_idle;

    if(!player_on_ground) {
        legs = spr_legs_jump;
    }
    else if(player_moving) {
        int step = ((int)(walk_anim * 0.35f)) & 1;

        legs = step ? spr_legs_a : spr_legs_b;
    }

    draw_figure(gs, legs, x, y, 3.9f, player_facing < 0, pal);
}

/* =========================================
   SMALL WILDLIFE
   ========================================= */

static void draw_birds(GSGLOBAL *gs)
{
    u64 bird = rgbs(58, 68, 84, 0x80);

    for(int i=0; i<5; i++) {
        float x = fmodf(world_time * 0.35f + (float)i * 210.0f, SCREEN_W + 200.0f)
                  - 100.0f;
        float y = 96.0f + sinf(world_time * 0.04f + (float)i) * 12.0f
                  + (float)i * 14.0f;
        float flap = sinf(world_time * 0.2f + (float)i) * 4.0f;

        line(gs, x - 8.0f, y, x, y + flap, bird);
        line(gs, x, y + flap, x + 8.0f, y, bird);
    }
}

static void draw_fireflies(GSGLOBAL *gs)
{
    if(daylight() > 0.35f)
        return;

    for(int i=0; i<16; i++) {
        float wx = (float)i * 190.0f + 60.0f;
        float sx = wx - camera_x;

        if(sx < -20.0f || sx > SCREEN_W + 20.0f)
            continue;

        float y = 300.0f + sinf(world_time * 0.03f + (float)i) * 40.0f;
        float pulse = 0.4f + 0.6f * (0.5f + 0.5f * sinf(world_time * 0.09f + (float)i));

        draw_disc(gs, sx, y, 3.0f, rgbs(220, 250, 150, (int)(0x20 * pulse)));
        rect(gs, sx - 1.0f, y - 1.0f, sx + 1.0f, y + 1.0f,
             rgbs(240, 255, 190, (int)(0x70 * pulse)));
    }
}

static void draw_butterflies(GSGLOBAL *gs)
{
    if(daylight() < 0.5f)
        return;

    for(int i=0; i<7; i++) {
        float wx = (float)i * 380.0f + 120.0f;
        float sx = wx - camera_x;

        if(sx < -30.0f || sx > SCREEN_W + 30.0f)
            continue;

        float t = world_time * 0.02f + (float)i;
        float y = 300.0f + sinf(t * 1.7f) * 26.0f + sinf(t * 0.6f) * 12.0f;
        float x = sx + cosf(t * 1.1f) * 18.0f;
        float flap = 2.0f + fabsf(sinf(world_time * 0.14f + (float)i)) * 3.0f;

        u64 wing = (i % 2 == 0)
            ? rgbs(250, 214, 120, 0x80)
            : rgbs(240, 170, 200, 0x80);

        rect(gs, x - flap, y, x, y + 4.0f, wing);
        rect(gs, x, y, x + flap, y + 4.0f, wing);
        rect(gs, x - 1.0f, y + 1.0f, x + 1.0f, y + 3.0f, rgbs(60, 50, 40, 0x80));
    }
}

static void draw_leaves(GSGLOBAL *gs)
{
    if(area_palette() != 1)
        return;

    u64 leaf = rgbs(150, 176, 96, 0x80);

    for(int i=0; i<14; i++) {
        float wx = (float)i * 240.0f;
        float sx = wx - camera_x + sinf(world_time * 0.01f + (float)i) * 30.0f;

        if(sx < -20.0f || sx > SCREEN_W + 20.0f)
            continue;

        float y = fmodf(world_time * 0.25f + (float)i * 47.0f, 360.0f) + 40.0f;
        float tilt = sinf(world_time * 0.06f + (float)i) * 3.0f;

        rect(gs, sx + tilt, y, sx + tilt + 5.0f, y + 2.0f, leaf);
    }
}

/* =========================================
   SPIRIT LIGHTS, MUSHROOMS, SPARKLES, GUIDE
   ========================================= */

static float orb_y(int area, int i, float *wx)
{
    float x, h;

    play_orb(area, i, &x, &h);
    *wx = x;

    return ground_y(x) - h + sinf(world_time * 0.07f + (float)i) * 4.0f;
}

static void draw_orbs(GSGLOBAL *gs)
{
    for(int i=0; i<ORBS_PER_AREA; i++) {
        float wx;
        float y = orb_y(cur_area, i, &wx);
        float sx = wx - camera_x;

        if(play_orb_taken(cur_area, i) || sx < -30.0f || sx > SCREEN_W + 30.0f)
            continue;

        float pulse = 1.0f + sinf(world_time * 0.15f + (float)i) * 0.18f;

        draw_disc(gs, sx, y, 16.0f * pulse, rgbs(140, 240, 255, 0x18));
        draw_disc(gs, sx, y, 9.0f * pulse, rgbs(170, 250, 255, 0x40));
        draw_disc(gs, sx, y, 4.0f, rgb(255, 255, 240));
    }
}

static void draw_glooms(GSGLOBAL *gs)
{
    for(int i=0; i<GLOOM_PER_AREA; i++) {
        if(!play_gloom_alive(i))
            continue;

        float wx = play_gloom_x(cur_area, i, world_time);
        float sx = wx - camera_x;

        if(sx < -40.0f || sx > SCREEN_W + 40.0f)
            continue;

        float gy = ground_y(wx);
        float bob = sinf(world_time * 0.12f + (float)i) * 3.0f;
        float y = gy - 15.0f + bob;
        float look = (player_x > wx) ? 3.0f : -3.0f;

        rect(gs, sx - 14.0f, gy - 3.0f, sx + 14.0f, gy + 1.0f,
             rgbs(10, 10, 20, 0x30));
        draw_disc(gs, sx, y, 22.0f, rgbs(120, 70, 190, 0x14));
        draw_disc(gs, sx, y, 15.0f, rgb(44, 36, 72));
        tri(gs, sx - 13.0f, y - 8.0f, sx - 6.0f, y - 14.0f, sx - 11.0f, y - 25.0f,
            rgb(44, 36, 72));
        tri(gs, sx + 13.0f, y - 8.0f, sx + 6.0f, y - 14.0f, sx + 11.0f, y - 25.0f,
            rgb(44, 36, 72));
        rect(gs, sx - 8.0f + look, y - 5.0f, sx - 3.0f + look, y + 1.0f,
             rgb(255, 232, 120));
        rect(gs, sx + 3.0f + look, y - 5.0f, sx + 8.0f + look, y + 1.0f,
             rgb(255, 232, 120));
    }
}

static void draw_mushrooms(GSGLOBAL *gs)
{
    for(int i=0; i<MUSH_PER_AREA; i++) {
        float wx = play_mushroom_x(cur_area, i);
        float sx = wx - camera_x;

        if(wx < 0.0f || sx < -40.0f || sx > SCREEN_W + 40.0f)
            continue;

        float base = ground_y(wx);

        rect(gs, sx - 6.0f, base - 14.0f, sx + 6.0f, base, rgb(236, 222, 190));
        tri(gs, sx - 24.0f, base - 12.0f, sx + 24.0f, base - 12.0f,
            sx, base - 34.0f, rgb(226, 92, 88));
        rect(gs, sx - 22.0f, base - 16.0f, sx + 22.0f, base - 11.0f,
             rgb(196, 68, 70));
        rect(gs, sx - 9.0f, base - 20.0f, sx - 4.0f, base - 16.0f,
             rgb(250, 240, 220));
        rect(gs, sx + 5.0f, base - 24.0f, sx + 9.0f, base - 20.0f,
             rgb(250, 240, 220));
    }
}

static void draw_sparks(GSGLOBAL *gs)
{
    for(int i=0; i<SPARK_MAX; i++) {
        const Spark *s = play_spark(i);

        if(s->life <= 0)
            continue;

        float sx = s->x - camera_x;
        int a = s->life * 6;
        u64 c = (s->tone == 0) ? rgbs(170, 250, 255, a)
              : (s->tone == 1) ? rgbs(255, 224, 120, a)
                               : rgbs(236, 232, 210, a);

        rect(gs, sx - 2.5f, s->y - 2.5f, sx + 2.5f, s->y + 2.5f, c);
    }
}

/* A gold arrow to the task: at the screen edge, or over the target */
static void draw_guide(GSGLOBAL *gs)
{
    int area;
    float x;

    if(game_state != GAME_PLAY || !story_objective(player_x, &area, &x))
        return;

    float bob = sinf(world_time * 0.12f) * 5.0f;
    u64 gold = rgb(255, 214, 90);
    float sx = x - camera_x;
    int dir = 0;

    if(area != cur_area)
        dir = (area > cur_area) ? 1 : -1;
    else if(sx < 20.0f)
        dir = -1;
    else if(sx > SCREEN_W - 20.0f)
        dir = 1;

    if(dir != 0) {
        float ax = (dir > 0) ? 614.0f + bob : 26.0f - bob;

        tri(gs, ax, 250.0f, ax - 24.0f * (float)dir, 232.0f,
            ax - 24.0f * (float)dir, 268.0f, gold);

        if(area != cur_area) {
            const char *name = story_area_info(area)->name;
            float w = text_width(name, 1.3f);
            float tx = (dir > 0) ? 626.0f - w : 14.0f;

            rect(gs, tx - 5.0f, 273.0f, tx + w + 5.0f, 288.0f,
                 rgbs(10, 16, 14, 0x60));
            draw_text(gs, name, tx, 276.0f, 1.3f, gold);
        }
    }
    else {
        float top = ground_y(x) - 140.0f + bob;

        tri(gs, sx - 11.0f, top - 16.0f, sx + 11.0f, top - 16.0f,
            sx, top, gold);
    }

    if(story_quest_ready() == 0 && area == cur_area)
        draw_text_center(gs, "HOLD L1 TO WAIT FOR THE HOUR",
                         378.0f, 1.4f, gold);
}

static void draw_combo(GSGLOBAL *gs)
{
    char buf[32];

    if(play_combo() < 2)
        return;

    snprintf(buf, sizeof(buf), "LIGHT CHAIN X%d", play_combo());
    draw_text_center(gs, buf, 142.0f, 2.0f, rgb(170, 250, 255));
}

/* =========================================
   INPUT
   ========================================= */

typedef struct {
    int move;
    int run;
    int jump;
    int interact;
    int rest;
    int up;
    int down;
    int save;
    int journal;
    int dash;
} InputFrame;

static InputFrame read_input(void)
{
    InputFrame in;

    in.move = 0;
    in.run = 0;
    in.jump = 0;
    in.interact = 0;
    in.rest = 0;
    in.up = 0;
    in.down = 0;
    in.save = 0;
    in.journal = 0;
    in.dash = 0;

    if(pad_ready && padGetState(0,0) == PAD_STATE_STABLE) {
        if(!analog_requested) {
            padSetMainMode(0,0,PAD_MMODE_DUALSHOCK,PAD_MMODE_LOCK);
            analog_requested = 1;
        }

        if(padRead(0,0,&pad)) {
            if(!(pad.btns & PAD_LEFT))
                in.move = -1;

            if(!(pad.btns & PAD_RIGHT))
                in.move = 1;

            int lx = (int)pad.ljoy_h;

            if(lx > 0 && lx < 93)
                in.move = -1;
            else if(lx > 163)
                in.move = 1;

            if(!(pad.btns & PAD_R1))
                in.run = 1;

            if(!(pad.btns & PAD_CROSS))
                in.jump = 1;

            if(!(pad.btns & PAD_CIRCLE))
                in.interact = 1;

            if(!(pad.btns & PAD_L1))
                in.rest = 1;

            if(!(pad.btns & PAD_UP))
                in.up = 1;

            if(!(pad.btns & PAD_DOWN))
                in.down = 1;

            if(!(pad.btns & PAD_START))
                in.save = 1;

            if(!(pad.btns & PAD_SELECT))
                in.journal = 1;

            if(!(pad.btns & PAD_SQUARE))
                in.dash = 1;
        }
    }

    return in;
}

/* The frame input is read once and used by every screen. */
static InputFrame frame_input;

static void rumble_pulse(int small, int large, int frames)
{
    if(!opt_rumble)
        return;

    rumble_small = small;
    rumble_large = large;
    rumble_timer = frames;
}

static void rumble_update(void)
{
    static char act[6] = {0, 0, 0, 0, 0, 0};

    if(!pad_ready || rumble_timer <= 0)
        return;

    rumble_timer--;

    act[0] = (char)rumble_small;
    act[1] = (char)rumble_large;

    if(rumble_timer == 0) {
        act[0] = 0;
        act[1] = 0;
    }

    padSetActDirect(0, 0, act);
}

/* =========================================
   GAME LOGIC
   ========================================= */

static void reset_game(void)
{
    story_init();
    play_reset();

    play_frames = 0;
    autosave_timer = 0;

    cur_area = 0;
    player_x = 90.0f;
    player_y = support_y(player_x);
    player_vy = 0.0f;
    player_on_ground = 1;
    player_facing = 1;
    player_running = 0;
    walk_anim = 0.0f;
    water_time = 0.0f;

    camera_x = 0.0f;

    game_state = GAME_PLAY;
    state_timer = 0.0f;
    hint_timer = 240.0f;
    gate_locked_flash = 0;

    printf("[Valley Walk] New walk\n");
}

static void enter_area(int area, float spawn_x)
{
    cur_area = area;
    play_sparks_clear();
    play_gloom_reset();
    dash_timer = 0;
    player_x = spawn_x;
    player_y = support_y(player_x);
    player_vy = 0.0f;
    player_on_ground = 1;
    water_time = 0.0f;

    camera_x = clampf(player_x - CAM_OFFSET, 0.0f, area_width() - SCREEN_W);
}

/* =========================================
   MEMORY CARD SAVE AND LOAD
   ========================================= */

/* quiet = 1 for autosave: write the card, leave the screen alone */
static int do_save(int quiet)
{
    SaveData data;

    story_save_to(&data);

    data.player_x = player_x;
    data.player_facing = player_facing > 0 ? 1 : -1;
    data.play_frames = play_frames;
    data.walks = 1;
    data.sound_on = opt_sound;
    data.rumble_on = opt_rumble;
    play_save_to(data.orbs);

    int ok = save_write(&data);

    save_broken = ok ? 0 : 1;

    if(quiet)
        return ok;

    if(ok) {
        story_notice_set("SAVED TO MEMORY CARD");
        rumble_pulse(1, 120, 10);
        sound_play(SFX_SAVE_OK);
    }
    else {
        story_notice_set("SAVE FAILED - CHECK CARD IN PORT 1");
        rumble_pulse(1, 220, 24);
        sound_play(SFX_SAVE_FAIL);
    }

    return ok;
}

static int do_load(void)
{
    SaveData data;

    if(!save_read(&data))
        return 0;

    if(!story_load_from(&data))
        return 0;

    play_reset();
    play_load_from(data.orbs);

    enter_area(data.area,
               clampf(data.player_x, 30.0f,
                      story_area_info(data.area)->width - 30.0f));

    player_facing = data.player_facing < 0 ? -1 : 1;
    play_frames = data.play_frames;
    autosave_timer = 0;
    cross_prev = 1;

    /* The card holds the sound and rumble choices. */
    opt_sound = data.sound_on ? 1 : 0;
    opt_rumble = data.rumble_on ? 1 : 0;
    sound_set_enabled(opt_sound);

    game_state = GAME_PLAY;
    hint_timer = 120.0f;

    story_notice_set("WALK LOADED FROM CARD");

    printf("[Valley Walk] Loaded from card\n");

    return 1;
}

static void new_walk(void)
{
    reset_game();
    game_state = GAME_PLAY;
    story_notice_set("NEW WALK");
}

/* The title has four rows: CONTINUE, NEW WALK, SOUND, RUMBLE. */
static void title_toggle(int row)
{
    if(row == 2) {
        opt_sound = !opt_sound;
        sound_set_enabled(opt_sound);

        if(opt_sound)
            sound_play(SFX_PICKUP);
    }
    else if(row == 3) {
        opt_rumble = !opt_rumble;

        if(opt_rumble)
            rumble_pulse(1, 140, 12);
    }
    else {
        return;
    }

    /* Keep the card in step, so CONTINUE brings the choice back. */
    if(title_has_save) {
        boot_save.sound_on = opt_sound;
        boot_save.rumble_on = opt_rumble;
        save_write(&boot_save);
    }
}

static void update_player(InputFrame in)
{
    int jump_pressed = in.jump && !cross_prev;
    int talk_pressed = in.interact && !circle_prev;

    cross_prev = in.jump;
    circle_prev = in.interact;

    player_running = in.run && in.move != 0;
    player_moving = (in.move != 0);

    /* every fully lit valley makes the run a little faster */
    float speed = player_running
        ? 5.5f + 0.25f * (float)play_valleys_lit()
        : 3.0f;

    if(in.move != 0) {
        float nx = player_x + (float)in.move * speed;

        if(!player_on_ground || support_y(nx) >= player_y - 24.0f)
            player_x = nx;

        player_facing = in.move;
        walk_anim += player_running ? 0.34f : 0.20f;
    }
    else {
        walk_anim *= 0.85f;
    }

    /* Square: a short fast dash. One in the air until you land. */
    int dash_pressed = in.dash && !dash_prev;

    dash_prev = in.dash;

    if(dash_cool > 0)
        dash_cool--;

    if(player_on_ground)
        dash_air = 1;

    if(dash_pressed && dash_cool == 0 && dash_timer == 0 &&
       (player_on_ground || dash_air)) {
        if(!player_on_ground)
            dash_air = 0;

        dash_timer = 10;
        dash_cool = 36;
        sound_note(330.0f, 0.09f, 0.16f);
    }

    if(dash_timer > 0) {
        float nx = player_x + (float)player_facing * 10.5f;

        dash_timer--;

        if(support_y(nx) >= player_y - 24.0f)
            player_x = nx;

        if(!player_on_ground)
            player_vy = 0.0f;

        play_burst(player_x - (float)player_facing * 14.0f, player_y - 24.0f, 2, 2);
    }

    float width = area_width();

    if(player_x < 14.0f)
        player_x = 14.0f;

    if(player_x > width - 14.0f)
        player_x = width - 14.0f;

    if(player_on_ground) {
        coyote = 7;
        air_jumps = 1;
    }
    else if(coyote > 0) {
        coyote--;
    }

    if(jump_pressed && coyote > 0) {
        player_vy = -9.0f;
        player_on_ground = 0;
        coyote = 0;
        sound_note(392.0f, 0.08f, 0.14f);
    }
    else if(jump_pressed && air_jumps > 0) {
        air_jumps--;
        player_vy = -8.5f;
        play_burst(player_x, player_y, 2, 8);
        sound_note(587.0f, 0.09f, 0.14f);
    }

    player_vy += 0.55f;
    player_y += player_vy;

    float ground = support_y(player_x);

    if(player_y >= ground) {
        player_y = ground;
        player_vy = 0.0f;
        player_on_ground = 1;
    }
    else {
        player_on_ground = 0;
    }

    /* Mushrooms throw the walker high */
    if(player_vy >= 0.0f) {
        for(int i=0; i<MUSH_PER_AREA; i++) {
            float mx = play_mushroom_x(cur_area, i);

            if(fabsf(player_x - mx) < 24.0f &&
               player_y >= ground_y(mx) - 30.0f) {
                player_vy = -13.5f;
                player_on_ground = 0;
                coyote = 0;
                air_jumps = 1;
                play_burst(mx, ground_y(mx) - 30.0f, 1, 10);
                sound_note(196.0f, 0.18f, 0.3f);
                sound_note(294.0f, 0.22f, 0.2f);
                break;
            }
        }
    }

    /* Gloom: stomp it from above, or dash through it */
    if(hurt_timer > 0)
        hurt_timer--;

    for(int i=0; i<GLOOM_PER_AREA; i++) {
        if(!play_gloom_alive(i))
            continue;

        float gx = play_gloom_x(cur_area, i, world_time);
        float gy = ground_y(gx);

        if(fabsf(player_x - gx) > 26.0f)
            continue;

        int stomp = player_vy > 0.0f && player_y <= gy - 14.0f &&
                    player_y >= gy - 46.0f;

        if(stomp || dash_timer > 0) {
            play_gloom_kill(i);
            play_combo_bump();
            play_burst(gx, gy - 15.0f, 1, 18);
            sound_note(784.0f, 0.12f, 0.25f);
            sound_note(1046.0f, 0.18f, 0.2f);
            rumble_pulse(1, 90, 6);

            if(stomp) {
                player_vy = -10.0f;
                player_on_ground = 0;
                coyote = 0;
                air_jumps = 1;
            }
        }
        else if(hurt_timer == 0 && player_y > gy - 24.0f) {
            float dir = (player_x < gx) ? -1.0f : 1.0f;
            float nx = player_x + dir * 44.0f;

            hurt_timer = 70;
            player_vy = -6.0f;
            player_on_ground = 0;

            if(support_y(nx) >= player_y - 24.0f)
                player_x = nx;

            play_combo_reset();
            play_burst(player_x, player_y - 30.0f, 2, 10);
            sound_note(147.0f, 0.25f, 0.3f);
            rumble_pulse(1, 160, 12);
        }
    }

    /* Spirit lights */
    for(int i=0; i<ORBS_PER_AREA; i++) {
        float wx;
        float oy = orb_y(cur_area, i, &wx);

        if(fabsf(player_x - wx) > 26.0f ||
           oy < player_y - 96.0f || oy > player_y + 12.0f)
            continue;

        int chain = play_orb_take(cur_area, i);

        if(chain == 0)
            continue;

        int step = chain < 12 ? chain : 12;

        play_burst(wx, oy, 0, 12);
        sound_note(523.3f * powf(2.0f, (float)(step - 1) / 6.0f),
                   0.22f, 0.28f);
        rumble_pulse(1, 0, 4);

        if(play_orbs_in(cur_area) == ORBS_PER_AREA) {
            story_notice_set("VALLEY FULLY LIT! YOU RUN FASTER");
            play_burst(wx, oy, 1, 48);
            sound_play(SFX_TASK);
            rumble_pulse(1, 200, 30);
            pending_save = 1;
        }
    }

    scarf_time += 0.08f + (player_running ? 0.1f : 0.0f);

    /* River hazard */
    int on_deck = area_river() &&
                  player_x > BRIDGE_LEFT && player_x < BRIDGE_RIGHT &&
                  player_y < BRIDGE_Y + 4.0f;

    int in_river = area_river() && over_river(player_x) && !on_deck &&
                   player_y > WATER_Y - 2.0f;

    if(in_river) {
        water_time += 1.0f;

        float nx = player_x - 0.5f;

        if(support_y(nx) >= player_y - 6.0f)
            player_x = nx;
    }
    else {
        water_time -= 2.0f;

        if(water_time < 0.0f)
            water_time = 0.0f;
    }

    if(water_time > 70.0f) {
        game_state = GAME_WON;
        state_timer = 220.0f;

        printf("[Valley Walk] Caught by the river\n");
    }

    /* Footsteps: one soft thud every few frames, faster at a run */
    if(player_moving && player_on_ground && !over_river(player_x)) {
        if(--step_timer <= 0) {
            step_timer = player_running ? 11 : 18;
            sound_play(SFX_STEP);
        }
    }
    else {
        step_timer = 8;
    }

    /* Talk, pick up, read a gate */
    if(talk_pressed && game_state == GAME_PLAY) {
        story_interact();

        if(story_take_pickup_flag())
            sound_play(SFX_PICKUP);
    }

    /* Area gates at both ends of the trail */
    if(game_state == GAME_PLAY) {
        if(player_x > width - 40.0f && in.move > 0) {
            if(cur_area + 1 < story_area_count()) {
                if(story_area_open(cur_area + 1)) {
                    enter_area(cur_area + 1, 60.0f);
                    story_dialog_clear();
                }
                else if(gate_locked_flash <= 0) {
                    gate_locked_flash = 180;

                    printf("[Valley Walk] Trail locked\n");
                }
            }
        }
        else if(player_x < 40.0f && in.move < 0 && cur_area > 0) {
            enter_area(cur_area - 1, story_area_info(cur_area - 1)->width - 60.0f);
            story_dialog_clear();
        }
    }

    if(gate_locked_flash > 0)
        gate_locked_flash--;

    /* Rest: L1 passes the hours faster */
    if(!in.rest) {
        rest_done = 0;
    }
    else if(!rest_done && game_state == GAME_PLAY) {
        int before = story_quest_ready();

        story_rest(1);

        /* Stop by itself when the hour of the task arrives */
        if(before == 0 && story_quest_ready() == 1) {
            rest_done = 1;
            story_notice_set("IT IS TIME");
            sound_play(SFX_PICKUP);
        }
    }
}

static void update_camera(void)
{
    float target = player_x - CAM_OFFSET;

    if(target < 0.0f)
        target = 0.0f;

    if(target > area_width() - SCREEN_W)
        target = area_width() - SCREEN_W;

    camera_x += (target - camera_x) * 0.14f;
}

static void update_state(void)
{
    world_time += 1.0f;

    if(hint_timer > 0.0f)
        hint_timer -= 1.0f;

    /* SELECT opens the field journal on the trail */
    if(game_state == GAME_PLAY) {
        if(frame_input.journal && !select_prev) {
            select_prev = 1;
            game_state = GAME_JOURNAL;
            story_dialog_clear();
            return;
        }

        select_prev = frame_input.journal;
    }

    /* The journal freezes the walk until it is closed */
    if(game_state == GAME_JOURNAL) {
        InputFrame in = frame_input;
        int close = (in.journal && !select_prev) ||
                    (in.jump && !cross_prev) ||
                    (in.interact && !circle_prev);

        if(close) {
            game_state = GAME_PLAY;
            cross_prev = 1;
            circle_prev = 1;
        }
        else {
            cross_prev = in.jump;
            circle_prev = in.interact;
        }

        select_prev = in.journal;

        return;
    }

    if(game_state == GAME_TITLE) {
        InputFrame in = frame_input;
        int first = title_has_save ? 0 : 1;
        int rows = 4;

        if(in.up && !up_prev) {
            title_choice--;

            if(title_choice < first)
                title_choice = rows - 1;
        }

        if(in.down && !down_prev) {
            title_choice++;

            if(title_choice >= rows)
                title_choice = first;
        }

        if(title_choice < first)
            title_choice = first;

        up_prev = in.up;
        down_prev = in.down;

        /* Left and right change the two options */
        if(in.move != 0 && move_prev == 0 && title_choice >= 2)
            title_toggle(title_choice);

        move_prev = in.move;

        if(in.jump && !cross_prev) {
            cross_prev = 1;

            if(title_choice == 2 || title_choice == 3)
                title_toggle(title_choice);
            else if(title_choice == 0 && title_has_save) {
                if(!do_load())
                    new_walk();
            }
            else {
                new_walk();
            }
        }
        else if(!in.jump) {
            cross_prev = 0;
        }

        return;
    }

    if(game_state == GAME_PLAY) {
        if(story_ending_active()) {
            game_state = GAME_ENDING;
            printf("[Valley Walk] Ending\n");
        }

        return;
    }

    if(game_state == GAME_WON) {
        state_timer -= 1.0f;

        if(state_timer <= 0.0f) {
            float px = 60.0f;
            float py = 0.0f;
            int area = cur_area;

            story_respawn(&px, &py, &area);
            enter_area(area, px);

            game_state = GAME_PLAY;
            water_time = 0.0f;
        }

        return;
    }

    if(game_state == GAME_ENDING) {
        InputFrame in = frame_input;

        if(in.jump && !cross_prev) {
            cross_prev = 1;
            new_walk();
        }
        else if(!in.jump) {
            cross_prev = 0;
        }
    }
}

/* =========================================
   HUD
   ========================================= */

static void panel_box(
    GSGLOBAL *gs,
    float x1, float y1,
    float x2, float y2
) {
    rect(gs, x1, y1, x2, y2, rgbs(10, 16, 14, 0x76));
    rect(gs, x1, y1, x2, y1 + 1.5f, rgbs(146, 168, 138, 0x30));
    rect(gs, x1, y1, x1 + 1.5f, y2, rgbs(146, 168, 138, 0x20));
}

static void draw_hud(GSGLOBAL *gs)
{
    const u64 white = rgbs(248, 248, 244, 0x80);
    const u64 soft = rgbs(198, 218, 198, 0x80);
    const u64 gold = rgbs(250, 216, 110, 0x80);
    const u64 dim = rgbs(168, 186, 170, 0x80);

    char buf[96];

    /* Area and clock */
    panel_box(gs, 14.0f, 14.0f, 372.0f, 76.0f);
    draw_text(gs, story_area_info(cur_area)->name, 26.0f, 22.0f, 2.0f, white);
    draw_text(gs, story_time_text(), 26.0f, 50.0f, 1.5f, soft);

    unsigned int secs = play_frames / 60u;

    snprintf(buf, sizeof(buf), "PLAY %u:%02u", secs / 60u, secs % 60u);
    draw_text(gs, buf, 252.0f, 50.0f, 1.5f, dim);

    /* Lights */
    panel_box(gs, 14.0f, 82.0f, 306.0f, 106.0f);
    snprintf(buf, sizeof(buf), "LIGHTS %d/%d  ALL %d  GLOOM %d",
             play_orbs_in(cur_area), ORBS_PER_AREA, play_orbs_total(),
             play_gloom_kills());
    draw_text(gs, buf, 26.0f, 89.0f, 1.4f, rgbs(170, 250, 255, 0x80));

    /* Quest panel */
    panel_box(gs, 384.0f, 14.0f, 626.0f, 132.0f);

    snprintf(buf, sizeof(buf), "TASK %d/%d",
             story_done_count() + (story_ending_active() ? 0 : 1),
             story_total_count());

    draw_text(gs, buf, 396.0f, 22.0f, 1.5f, gold);
    draw_text(gs, story_quest_area(), 396.0f, 36.0f, 1.2f, dim);

    draw_text_wrap(gs, story_quest_title(), 396.0f, 50.0f, 1.25f,
                   222.0f, white, 2);
    draw_text_wrap(gs, story_quest_hint(), 396.0f, 75.0f, 1.0f,
                   222.0f, soft, 4);

    /* Progress dots for collect and visit tasks */
    int need = story_quest_need();
    int have = story_quest_progress();

    if(need > 0) {
        for(int i=0; i<need && i<8; i++) {
            float x = 396.0f + (float)i * 16.0f;

            rect(gs, x, 118.0f, x + 10.0f, 126.0f,
                 i < have ? gold : rgbs(74, 88, 78, 0x76));
        }
    }

    /* Controls */
    panel_box(gs, 14.0f, 396.0f, 626.0f, 438.0f);
    draw_text(gs, "D-PAD WALK  CROSS JUMP X2  SQUARE DASH  R1 RUN",
              26.0f, 404.0f, 1.4f, soft);
    draw_text(gs, "CIRCLE TALK   L1 WAIT   START SAVE   SELECT JOURNAL",
              26.0f, 420.0f, 1.4f, soft);

    /* Start hint */
    if(hint_timer > 0.0f && game_state == GAME_PLAY) {
        panel_box(gs, 130.0f, 236.0f, 510.0f, 292.0f);
        draw_text_center(gs, "VALLEY WALK", 246.0f, 2.5f, gold);
        draw_text_center(gs, "CATCH THE LIGHTS - STOMP THE GLOOM", 274.0f, 1.5f, white);
    }

    /* Dialog */
    if(story_dialog_active()) {
        panel_box(gs, 40.0f, 320.0f, 600.0f, 392.0f);
        rect(gs, 40.0f, 320.0f, 600.0f, 324.0f, gold);
        draw_text_wrap(gs, story_dialog(), 56.0f, 334.0f, 1.6f, 520.0f, white, 3);
        draw_text(gs, "CIRCLE TO CLOSE", 460.0f, 376.0f, 1.0f, dim);
    }

    /* Quest notice */
    if(story_notice_active() && !story_ending_active()) {
        float w = text_width(story_notice(), 1.6f);

        rect(gs, (SCREEN_W - w) * 0.5f - 16.0f, 186.0f,
             (SCREEN_W + w) * 0.5f + 16.0f, 220.0f, rgbs(10, 16, 14, 0x76));

        draw_text_center(gs, story_notice(), 196.0f, 1.6f, gold);
    }

    /* Locked trail */
    if(gate_locked_flash > 0) {
        rect(gs, 140.0f, 186.0f, 500.0f, 226.0f, rgbs(10, 16, 14, 0x76));
        draw_text_center(gs, "TRAIL LOCKED. FINISH THE TASK", 196.0f, 1.5f,
                         rgbs(236, 152, 120, 0x80));
    }

    /* Caught */
    if(game_state == GAME_WON) {
        u64 red = rgbs(206, 82, 64, 0x80);

        rect(gs, 0.0f, 0.0f, SCREEN_W, 8.0f, red);
        rect(gs, 0.0f, 440.0f, SCREEN_W, 448.0f, red);
        panel_box(gs, 90.0f, 150.0f, 550.0f, 250.0f);

        draw_text_center(gs, "CAUGHT BY THE RIVER", 172.0f, 3.0f, red);
        draw_text_center(gs, "STAY ON THE TRAIL", 216.0f, 2.0f, white);
    }
}

/* =========================================
   FIELD JOURNAL (SELECT)
   ========================================= */

static void draw_journal(GSGLOBAL *gs)
{
    const u64 gold = rgbs(250, 216, 110, 0x80);
    const u64 white = rgbs(248, 248, 244, 0x80);
    const u64 soft = rgbs(200, 216, 200, 0x80);
    const u64 dim = rgbs(150, 168, 152, 0x80);
    const u64 open_c = rgbs(120, 214, 142, 0x80);
    const u64 shut_c = rgbs(226, 142, 118, 0x80);

    char buf[96];

    /* A solid page: nothing of the trail shows through */
    rect(gs, 0.0f, 0.0f, SCREEN_W, SCREEN_H, rgbs(12, 20, 18, 0x80));
    rect(gs, 6.0f, 6.0f, SCREEN_W - 6.0f, 10.0f, rgbs(146, 168, 138, 0x40));
    rect(gs, 6.0f, SCREEN_H - 10.0f, SCREEN_W - 6.0f, SCREEN_H - 6.0f,
         rgbs(146, 168, 138, 0x40));

    /* Header */
    panel_box(gs, 14.0f, 14.0f, 626.0f, 96.0f);
    draw_text(gs, "FIELD JOURNAL", 28.0f, 22.0f, 2.2f, gold);

    unsigned int secs = play_frames / 60u;

    snprintf(buf, sizeof(buf), "PLAY %u:%02u", secs / 60u, secs % 60u);
    draw_text(gs, buf, 340.0f, 24.0f, 1.6f, soft);
    draw_text(gs, story_time_text(), 340.0f, 46.0f, 1.5f, soft);

    snprintf(buf, sizeof(buf), "TASKS %d OF %d", story_done_count(),
             story_total_count());
    draw_text(gs, buf, 340.0f, 68.0f, 1.5f, gold);

    /* Valleys */
    panel_box(gs, 14.0f, 106.0f, 300.0f, 386.0f);

    for(int i=0; i<story_area_count() && i<7; i++) {
        float y = 120.0f + (float)i * 36.0f;
        int open = story_area_open(i);

        if(i == cur_area)
            rect(gs, 20.0f, y - 4.0f, 25.0f, y + 12.0f, gold);

        snprintf(buf, sizeof(buf), "%d %s", i + 1, story_area_info(i)->name);
        draw_text(gs, buf, 32.0f, y, 1.4f, open ? white : dim);

        snprintf(buf, sizeof(buf), "%d/%d",
                 story_area_task_done(i), story_area_task_total(i));
        draw_text(gs, buf, 196.0f, y, 1.2f, soft);

        snprintf(buf, sizeof(buf), "LIGHTS %d/%d", play_orbs_in(i), ORBS_PER_AREA);
        draw_text(gs, buf, 44.0f, y + 14.0f, 1.0f, rgbs(170, 250, 255, 0x80));

        draw_text(gs, open ? "OPEN" : "LOCKED", 246.0f, y, 1.2f,
                  open ? open_c : shut_c);
    }

    /* Trail map */
    panel_box(gs, 312.0f, 106.0f, 626.0f, 250.0f);
    draw_text(gs, "THE TRAIL", 326.0f, 116.0f, 1.5f, gold);

    float total = 0.0f;

    for(int i=0; i<story_area_count(); i++)
        total += story_area_info(i)->width;

    float x = 330.0f;
    float span = 272.0f;
    float walk = 0.0f;

    for(int i=0; i<story_area_count() && total > 0.0f; i++) {
        float w = story_area_info(i)->width / total * span;

        rect(gs, x, 170.0f, x + w - 3.0f, 188.0f,
             (i == cur_area) ? rgbs(240, 200, 120, 0x60)
                             : rgbs(78, 100, 84, 0x50));
        x += w;
    }

    for(int i=0; i<cur_area; i++)
        walk += story_area_info(i)->width;

    walk += player_x;

    if(total > 0.0f) {
        float mx = 330.0f + (walk / total) * span;

        rect(gs, mx - 3.0f, 162.0f, mx + 3.0f, 196.0f, gold);
        draw_text(gs, "YOU", mx - 11.0f, 200.0f, 1.0f, gold);
    }

    draw_text(gs, "LEFT TO RIGHT: THE SEVEN VALLEYS", 326.0f, 226.0f, 1.1f, dim);

    /* Current task */
    panel_box(gs, 312.0f, 260.0f, 626.0f, 386.0f);
    draw_text(gs, "NOW", 326.0f, 268.0f, 1.3f, dim);
    draw_text_wrap(gs, story_quest_title(), 326.0f, 286.0f, 1.6f, 282.0f, white, 2);
    draw_text_wrap(gs, story_quest_hint(), 326.0f, 322.0f, 1.3f, 282.0f, soft, 3);

    /* Footer */
    panel_box(gs, 14.0f, 396.0f, 626.0f, 436.0f);
    draw_text(gs, "SELECT OR CROSS TO CLOSE", 26.0f, 406.0f, 1.4f, soft);
}

static void draw_title(GSGLOBAL *gs)
{
    const u64 gold = rgbs(250, 220, 130, 0x80);
    const u64 white = rgbs(248, 248, 244, 0x80);
    const u64 soft = rgbs(206, 220, 206, 0x80);
    const u64 dim = rgbs(150, 168, 152, 0x80);
    char buf[64];

    rect(gs, 0.0f, 0.0f, SCREEN_W, SCREEN_H, rgbs(8, 14, 22, 0x48));
    panel_box(gs, 80.0f, 76.0f, 560.0f, 420.0f);

    draw_text_center(gs, "MUEANG ISARA", 100.0f, 4.0f, gold);
    draw_text_center(gs, "VALLEY WALK", 156.0f, 2.0f, white);
    draw_text_center(gs, "SEVEN VALLEYS - SIXTEEN VILLAGERS - THIRTY TWO TASKS",
                     188.0f, 1.2f, soft);

    if(title_has_save) {
        unsigned int secs = boot_save.play_frames / 60u;

        snprintf(buf, sizeof(buf), "CONTINUE  DAY %d  %02d:%02d  PLAY %u:%02u",
                 boot_save.day, boot_save.minutes / 60,
                 boot_save.minutes % 60, secs / 60u, secs % 60u);

        draw_text_center(gs, buf, 216.0f, 1.5f,
                         title_choice == 0 ? gold : dim);
    }
    else {
        draw_text_center(gs, "NO SAVE ON THE CARD YET", 216.0f, 1.2f, dim);
    }

    if(boot_save_state == SAVE_STATE_BROKEN) {
        draw_text_center(gs, "SAVE FILE DAMAGED - A NEW WALK REPLACES IT",
                         240.0f, 1.2f, rgbs(238, 158, 128, 0x80));
    }

    draw_text_center(gs, "NEW WALK", 268.0f, 1.5f,
                     title_choice == 1 ? gold : dim);

    draw_text_center(gs, opt_sound ? "SOUND  ON" : "SOUND  OFF",
                     302.0f, 1.5f, title_choice == 2 ? gold : dim);
    draw_text_center(gs, opt_rumble ? "RUMBLE  ON" : "RUMBLE  OFF",
                     328.0f, 1.5f, title_choice == 3 ? gold : dim);

    draw_text_center(gs, "UP AND DOWN TO CHOOSE - LEFT AND RIGHT TO CHANGE",
                     360.0f, 1.1f, soft);
    draw_text_center(gs, "MEMORY CARD IN PORT 1 - SLOT 1", 382.0f, 1.1f, dim);
    draw_text_center(gs, "PRESS CROSS", 400.0f, 1.4f, white);
}

static void draw_ending(GSGLOBAL *gs)
{
    rect(gs, 0.0f, 0.0f, SCREEN_W, SCREEN_H, rgbs(10, 12, 22, 0x74));

    const u64 gold = rgbs(250, 220, 130, 0x80);
    const u64 white = rgbs(248, 248, 244, 0x80);
    const u64 soft = rgbs(210, 222, 210, 0x80);

    for(int i=4; i>=0; i--) {
        float y = 120.0f + (float)i * 34.0f;

        rect(gs, 120.0f, y, 520.0f, y + 28.0f,
             rgbs(255, 214, 150, (int)(0x06 + 0x02 * (float)i)));
    }

    draw_text_center(gs, story_ending_line(0), 110.0f, 3.0f, gold);

    for(int i=1; i<6; i++) {
        if(story_ending_line(i)[0] == '\0')
            continue;

        draw_text_center(gs, story_ending_line(i), 170.0f + (float)(i-1) * 22.0f,
                         1.6f, (i < 4) ? white : soft);
    }

    rect(gs, 200.0f, 320.0f, 440.0f, 352.0f, rgbs(20, 28, 24, 0x60));
    draw_text_center(gs, story_ending_line(7), 332.0f, 1.5f, gold);
}

/* =========================================
   MAIN
   ========================================= */

int main(void)
{
    /* A big one-shot queue: the text is thousands of small sprites
       and overflowing the default queue corrupts memory. */
    GSGLOBAL *gs = gsKit_init_global_custom(
        1536 * 1024, GS_RENDER_QUEUE_PER_POOLSIZE);

    if(gs == NULL)
        return 1;

    SifInitRpc(0);

    int sio = SifLoadModule("rom0:XSIO2MAN", 0, NULL);

    if(sio >= 0) {
        int pman = SifLoadModule("rom0:XPADMAN", 0, NULL);

        if(pman >= 0) {
            if(padInit(0) == 1) {
                if(padPortOpen(0,0,padBuf) != 0) {
                    static char act_align[6] = {0, 1, -1, -1, -1, -1};

                    pad_ready = 1;
                    padSetActAlign(0, 0, act_align);
                }
            }
        }
    }

    dmaKit_init(
        D_CTRL_RELE_OFF,
        D_CTRL_MFD_OFF,
        D_CTRL_STS_UNSPEC,
        D_CTRL_STD_OFF,
        D_CTRL_RCYC_8,
        1 << DMA_CHANNEL_GIF
    );

    dmaKit_chan_init(DMA_CHANNEL_GIF);

    gs->PSM = GS_PSM_CT24;
    gs->PSMZ = GS_PSMZ_32;
    gs->ZBuffering = GS_SETTING_OFF;

    gs->PrimAlphaEnable = GS_SETTING_ON;

    gsKit_init_screen(gs);
    gsKit_mode_switch(gs, GS_ONESHOT);

    /* Real see-through glows, mist and panels */
    gsKit_set_test(gs, GS_ATEST_OFF);
    gsKit_set_primalpha(gs, GS_SETREG_ALPHA(0, 1, 0, 1, 0), 0);

    save_init();

    if(!sound_init())
        printf("[Valley Walk] No sound\n");

    boot_save_state = save_state();
    title_has_save = (boot_save_state == SAVE_STATE_OK) && save_read(&boot_save);
    title_choice = title_has_save ? 0 : 1;

    if(title_has_save) {
        opt_sound = boot_save.sound_on ? 1 : 0;
        opt_rumble = boot_save.rumble_on ? 1 : 0;
    }

    sound_set_enabled(opt_sound);

    reset_game();
    game_state = GAME_TITLE;

    while(1) {
        InputFrame in = read_input();

        frame_input = in;

        /* START: save now */
        if(in.save && !start_prev) {
            start_prev = 1;

            if(game_state == GAME_PLAY)
                do_save(0);
        }
        else if(!in.save) {
            start_prev = 0;
        }

        if(game_state == GAME_PLAY) {
            update_player(in);

            story_tick(player_x, player_y, player_on_ground, cur_area,
                       player_x > area_width() - 60.0f);

            play_frames++;
            autosave_timer++;

            if(story_take_save_flag())
                pending_save = 1;

            /* Autosave after a quest, a new day, or every 60 seconds.
               If a write failed, stop trying until START tries again. */
            if(!save_broken && (pending_save || autosave_timer >= 3600)) {
                autosave_timer = 0;

                if(do_save(1))
                    pending_save = 0;
            }

            if(story_done_count() != last_done_count) {
                last_done_count = story_done_count();
                rumble_pulse(1, 190, 18);
                sound_play(SFX_TASK);
            }
        }

        rumble_update();
        if(game_state != GAME_WON)
            sound_music_tick(daylight() < 0.45f);

        sound_tick();
        play_tick();

        update_camera();
        update_state();

        gsKit_clear(gs, GS_SETREG_RGBAQ(52, 92, 132, 0x80, 0));

        if(game_state == GAME_TITLE) {
            draw_sky(gs);
            draw_mountains(gs);
            draw_hills(gs);
            draw_trees(gs);
            draw_ground(gs);
            draw_title(gs);
        }
        else {
            draw_sky(gs);
            draw_stars(gs);
            draw_moon(gs);
            draw_sun(gs);
            draw_clouds(gs);
            draw_mountains(gs);
            draw_birds(gs);
            draw_hills(gs);
            draw_trees(gs);
            draw_huts(gs);
            draw_ground(gs);
            draw_river(gs);
            draw_bridge(gs);
            draw_mist(gs);
            draw_landmarks(gs);
            draw_props(gs);
            draw_mushrooms(gs);
            draw_orbs(gs);
            draw_glooms(gs);
            draw_villagers(gs);
            draw_flowers(gs);
            draw_butterflies(gs);
            draw_leaves(gs);
            draw_fireflies(gs);
            draw_player(gs);
            draw_sparks(gs);
            draw_guide(gs);

            if(game_state == GAME_ENDING)
                draw_ending(gs);
            else if(game_state == GAME_JOURNAL) {
                draw_hud(gs);
                draw_journal(gs);
            }
            else {
                draw_hud(gs);
                draw_combo(gs);
            }
        }

        gsKit_queue_exec(gs);
        gsKit_sync_flip(gs);
    }

    return 0;
}
