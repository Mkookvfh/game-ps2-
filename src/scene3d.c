/* =========================================
   MUEANG ISARA - VALLEY WALK
   2D side-view nature exploration for PS2
   No enemies. Visit three viewpoints.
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

#define SCREEN_W 640.0f
#define SCREEN_H 448.0f

#define WORLD_W      2900.0f
#define VIEW_COUNT   3
#define CAM_OFFSET   250.0f

#define RIVER_LEFT   1180.0f
#define RIVER_RIGHT  1420.0f
#define RIVER_BED    392.0f
#define WATER_Y      366.0f
#define BRIDGE_LEFT  1180.0f
#define BRIDGE_RIGHT 1376.0f
#define BRIDGE_Y     352.0f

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
    {'-', {".....",".....",".....","#####",".....",".....","....."}},
    {'!', {"..#..","..#..","..#..","..#..","..#..",".....","..#.."}},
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

                rect(
                    gs,
                    gx, gy,
                    gx + scale, gy + scale,
                    color
                );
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

/* =========================================
   STATE
   ========================================= */

enum {
    GAME_PLAY = 0,
    GAME_WON = 1,
    GAME_CAUGHT = 2
};

static int game_state = GAME_PLAY;
static float state_timer = 0.0f;
static float hint_timer = 300.0f;

static float player_x = 90.0f;
static float player_y = 0.0f;
static float player_vy = 0.0f;
static int player_on_ground = 0;
static int player_facing = 1;
static int player_running = 0;
static float walk_anim = 0.0f;
static float water_time = 0.0f;

static float camera_x = 0.0f;
static float world_time = 0.0f;

static int views_done = 0;
static int view_visited[VIEW_COUNT] = {0, 0, 0};

static const float view_x[VIEW_COUNT] = {
    700.0f, 1500.0f, 2350.0f
};

/* PS2 controller */
static unsigned char padBuf[256] __attribute__((aligned(64)));
static struct padButtonStatus pad;
static int pad_ready = 0;
static int analog_requested = 0;
static int cross_prev = 0;

/* =========================================
   WORLD TERRAIN
   ========================================= */

static float ground_y(float x)
{
    return 356.0f +
        sinf(x * 0.0023f) * 20.0f +
        sinf(x * 0.0087f) * 7.0f;
}

static int over_river(float x)
{
    return x > RIVER_LEFT && x < RIVER_RIGHT;
}

static float support_y(float x)
{
    if(over_river(x)) {
        if(x > BRIDGE_LEFT && x < BRIDGE_RIGHT)
            return BRIDGE_Y;

        return RIVER_BED;
    }

    /* Gentle far bank so the walker can climb out of the water */
    if(x >= RIVER_RIGHT && x < RIVER_RIGHT + 36.0f) {
        float t = (x - RIVER_RIGHT) / 36.0f;

        return RIVER_BED + (ground_y(x) - RIVER_BED) * t;
    }

    return ground_y(x);
}

/* =========================================
   SKY, SUN, CLOUDS, MOUNTAINS
   ========================================= */

static void draw_sky(GSGLOBAL *gs)
{
    int bands = 24;
    float sky_bottom = 420.0f;

    for(int i=0; i<bands; i++) {
        float t = (float)i / (float)(bands - 1);

        int r = (int)(70.0f + 170.0f * t);
        int g = (int)(120.0f + 90.0f * t);
        int b = (int)(165.0f - 40.0f * t);

        if(r > 255) r = 255;
        if(g > 255) g = 255;
        if(b > 255) b = 255;

        float y1 = (float)i * sky_bottom / bands;
        float y2 = (float)(i + 1) * sky_bottom / bands;

        rect(
            gs,
            0.0f, y1,
            SCREEN_W, y2,
            GS_SETREG_RGBAQ(r, g, b, 0xFF, 0)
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

        rect(
            gs,
            cx - span, cy + dy,
            cx + span, cy + dy + 1.0f,
            color
        );
    }
}

static void draw_sun(GSGLOBAL *gs)
{
    float cx = 470.0f;
    float cy = 128.0f;

    u64 glow1 = GS_SETREG_RGBAQ(255, 214, 140, 0x28, 0);
    u64 glow2 = GS_SETREG_RGBAQ(255, 232, 168, 0x38, 0);
    u64 glow3 = GS_SETREG_RGBAQ(255, 244, 198, 0x50, 0);
    u64 core  = GS_SETREG_RGBAQ(255, 250, 222, 0xFF, 0);

    draw_disc(gs, cx, cy, 96.0f, glow1);
    draw_disc(gs, cx, cy, 66.0f, glow2);
    draw_disc(gs, cx, cy, 44.0f, glow3);
    draw_disc(gs, cx, cy, 26.0f, core);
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
    u64 cloud = GS_SETREG_RGBAQ(252, 244, 238, 0x60, 0);

    for(int i=0; i<6; i++) {
        float base = (float)i * 520.0f + world_time * 0.12f;
        float x = fmodf(base - camera_x * 0.15f, 2600.0f);

        if(x < -160.0f)
            x += 2600.0f;

        if(x > SCREEN_W + 160.0f)
            continue;

        draw_cloud(
            gs,
            x,
            58.0f + (float)(i % 3) * 34.0f,
            0.8f + (float)(i % 2) * 0.3f,
            cloud
        );
    }
}

static void draw_mountains(GSGLOBAL *gs)
{
    u64 far  = GS_SETREG_RGBAQ(96, 118, 150, 0x80, 0);
    u64 far2 = GS_SETREG_RGBAQ(120, 140, 168, 0x80, 0);
    u64 snow = GS_SETREG_RGBAQ(238, 244, 250, 0x80, 0);

    float offset = camera_x * 0.22f;

    for(int i=0; i<9; i++) {
        float bx = (float)i * 220.0f - fmodf(offset, 220.0f);
        float h = 120.0f + (float)((i * 37) % 60);
        float base = 300.0f;

        tri(gs, bx - 130.0f, base, bx + 130.0f, base, bx, base - h, far);

        tri(
            gs,
            bx - 34.0f, base - h + 34.0f,
            bx + 34.0f, base - h + 34.0f,
            bx, base - h,
            snow
        );
    }

    for(int i=0; i<8; i++) {
        float bx = (float)i * 260.0f - fmodf(camera_x * 0.32f, 260.0f);
        float h = 90.0f + (float)((i * 53) % 50);

        tri(
            gs,
            bx - 150.0f, 336.0f,
            bx + 150.0f, 336.0f,
            bx, 336.0f - h,
            far2
        );
    }
}

/* =========================================
   HILLS AND GROUND
   ========================================= */

static void draw_hills(GSGLOBAL *gs)
{
    u64 hill = GS_SETREG_RGBAQ(92, 138, 96, 0x80, 0);
    u64 hill2 = GS_SETREG_RGBAQ(76, 122, 86, 0x80, 0);

    for(int layer=0; layer<2; layer++) {
        float parallax = (layer == 0) ? 0.5f : 0.72f;
        float offset = camera_x * parallax;
        float base = (layer == 0) ? 318.0f : 336.0f;
        float amp = (layer == 0) ? 22.0f : 16.0f;
        u64 color = (layer == 0) ? hill : hill2;

        for(float x=0.0f; x<SCREEN_W; x+=20.0f) {
            float wx = offset + x;
            float top = base + sinf(wx * 0.004f) * amp +
                        sinf(wx * 0.011f) * 6.0f;

            rect(gs, x, top, x + 21.0f, 448.0f, color);
        }
    }
}

static void draw_ground(GSGLOBAL *gs)
{
    const u64 grass_top = GS_SETREG_RGBAQ(112, 176, 96, 0x80, 0);
    const u64 grass_mid = GS_SETREG_RGBAQ(88, 146, 80, 0x80, 0);
    const u64 soil = GS_SETREG_RGBAQ(92, 68, 48, 0x80, 0);
    const u64 soil_dark = GS_SETREG_RGBAQ(66, 48, 34, 0x80, 0);

    for(float x=0.0f; x<SCREEN_W; x+=8.0f) {
        float wx = camera_x + x;
        float top = support_y(wx);

        if(!over_river(wx) && top < 440.0f) {
            rect(gs, x, top, x + 9.0f, top + 7.0f, grass_top);
            rect(gs, x, top + 7.0f, x + 9.0f, top + 16.0f, grass_mid);
        }

        float soil_top = over_river(wx) ? RIVER_BED : top + 16.0f;

        if(soil_top < 448.0f) {
            rect(gs, x, soil_top, x + 9.0f, 410.0f, soil);
            rect(gs, x, 410.0f, x + 9.0f, 448.0f, soil_dark);
        }
    }
}

static void draw_river(GSGLOBAL *gs)
{
    float left = RIVER_LEFT - camera_x;
    float right = RIVER_RIGHT - camera_x;

    if(right < 0.0f || left > SCREEN_W)
        return;

    u64 water = GS_SETREG_RGBAQ(52, 118, 148, 0x80, 0);
    u64 water_light = GS_SETREG_RGBAQ(96, 168, 190, 0x80, 0);
    u64 bank = GS_SETREG_RGBAQ(78, 112, 70, 0x80, 0);

    rect(gs, left - 16.0f, RIVER_BED - 10.0f, left + 4.0f, 448.0f, bank);
    rect(gs, right - 4.0f, RIVER_BED - 10.0f, right + 16.0f, 448.0f, bank);

    rect(gs, left, WATER_Y, right, RIVER_BED + 6.0f, water);

    for(int i=0; i<9; i++) {
        float y = WATER_Y + 3.0f + (float)i * 2.4f;
        float shift = sinf(world_time * 0.08f + (float)i) * 6.0f;

        line(
            gs,
            left + 10.0f + shift, y,
            right - 18.0f + shift, y,
            water_light
        );
    }
}

static void draw_bridge(GSGLOBAL *gs)
{
    float left = BRIDGE_LEFT - camera_x;
    float right = BRIDGE_RIGHT - camera_x;

    if(right < -40.0f || left > SCREEN_W + 40.0f)
        return;

    u64 wood = GS_SETREG_RGBAQ(146, 104, 62, 0x80, 0);
    u64 wood_dark = GS_SETREG_RGBAQ(100, 68, 40, 0x80, 0);
    u64 rail = GS_SETREG_RGBAQ(120, 82, 48, 0x80, 0);

    /* Deck: it stops short of the far bank, so there is a gap to jump */
    rect(gs, left, BRIDGE_Y, right, BRIDGE_Y + 10.0f, wood);

    for(float x=left; x<right; x+=14.0f) {
        rect(gs, x, BRIDGE_Y, x + 2.0f, BRIDGE_Y + 12.0f, wood_dark);
    }

    /* Posts down into the water */
    for(float x=left+30.0f; x<right-10.0f; x+=54.0f) {
        rect(gs, x, BRIDGE_Y + 8.0f, x + 5.0f, RIVER_BED + 6.0f, wood_dark);
    }

    /* Left rail, the far end has no rail: it is broken */
    rect(gs, left, BRIDGE_Y - 26.0f, left + 5.0f, BRIDGE_Y + 10.0f, rail);
    rect(gs, left, BRIDGE_Y - 26.0f, right - 8.0f, BRIDGE_Y - 20.0f, rail);

    for(float x=left+20.0f; x<right-40.0f; x+=26.0f) {
        rect(gs, x, BRIDGE_Y - 26.0f, x + 4.0f, BRIDGE_Y, rail);
    }
}

/* =========================================
   TREES AND DETAILS
   ========================================= */

static void draw_tree(
    GSGLOBAL *gs,
    float x,
    float base_y,
    float scale
) {
    u64 trunk = GS_SETREG_RGBAQ(96, 66, 42, 0x80, 0);
    u64 leaf1 = GS_SETREG_RGBAQ(64, 138, 76, 0x80, 0);
    u64 leaf2 = GS_SETREG_RGBAQ(48, 116, 66, 0x80, 0);
    u64 leaf3 = GS_SETREG_RGBAQ(82, 158, 88, 0x80, 0);

    rect(
        gs,
        x - 5.0f * scale, base_y - 58.0f * scale,
        x + 5.0f * scale, base_y,
        trunk
    );

    tri(
        gs,
        x - 42.0f * scale, base_y - 52.0f * scale,
        x + 42.0f * scale, base_y - 52.0f * scale,
        x, base_y - 128.0f * scale,
        leaf2
    );

    tri(
        gs,
        x - 34.0f * scale, base_y - 82.0f * scale,
        x + 34.0f * scale, base_y - 82.0f * scale,
        x, base_y - 146.0f * scale,
        leaf1
    );

    tri(
        gs,
        x - 22.0f * scale, base_y - 108.0f * scale,
        x + 22.0f * scale, base_y - 108.0f * scale,
        x, base_y - 160.0f * scale,
        leaf3
    );
}

static void draw_trees(GSGLOBAL *gs)
{
    static const float far_x[8] = {
        120.0f, 330.0f, 560.0f, 760.0f,
        980.0f, 1620.0f, 1890.0f, 2180.0f
    };

    static const float near_x[9] = {
        40.0f, 240.0f, 430.0f, 620.0f, 880.0f,
        1080.0f, 1560.0f, 1960.0f, 2260.0f
    };

    for(int i=0; i<8; i++) {
        float sx = far_x[i] - camera_x * 0.85f;

        if(sx < -140.0f || sx > SCREEN_W + 140.0f)
            continue;

        draw_tree(gs, sx, ground_y(far_x[i] + camera_x * 0.15f), 0.62f);
    }

    for(int i=0; i<9; i++) {
        float sx = near_x[i] - camera_x;

        if(sx < -180.0f || sx > SCREEN_W + 180.0f)
            continue;

        draw_tree(gs, sx, ground_y(near_x[i]), 1.0f);
    }
}

static void draw_flowers(GSGLOBAL *gs)
{
    const u64 pink = GS_SETREG_RGBAQ(240, 158, 186, 0x80, 0);
    const u64 white = GS_SETREG_RGBAQ(246, 240, 222, 0x80, 0);
    const u64 yellow = GS_SETREG_RGBAQ(248, 214, 96, 0x80, 0);

    for(int i=0; i<46; i++) {
        float wx = (float)i * 62.0f + (float)((i * 29) % 37);
        float sx = wx - camera_x;

        if(sx < -10.0f || sx > SCREEN_W + 10.0f)
            continue;

        float gy = support_y(wx);
        float y = gy - 4.0f - (float)((i * 13) % 5);

        u64 color = (i % 3 == 0) ? pink : ((i % 3 == 1) ? white : yellow);

        rect(gs, sx, y, sx + 4.0f, y + 4.0f, color);
        rect(gs, sx + 1.0f, y + 4.0f, sx + 3.0f, y + 10.0f,
             GS_SETREG_RGBAQ(70, 130, 70, 0x80, 0));
    }
}

static void draw_birds(GSGLOBAL *gs)
{
    u64 bird = GS_SETREG_RGBAQ(58, 68, 84, 0x80, 0);

    for(int i=0; i<4; i++) {
        float x = fmodf(
            world_time * 0.35f + (float)i * 210.0f,
            SCREEN_W + 200.0f
        ) - 100.0f;

        float y = 96.0f + sinf(world_time * 0.04f + (float)i) * 12.0f
                  + (float)i * 14.0f;

        float flap = sinf(world_time * 0.2f + (float)i) * 4.0f;

        line(gs, x - 8.0f, y, x, y + flap, bird);
        line(gs, x, y + flap, x + 8.0f, y, bird);
    }
}

/* =========================================
   VIEWPOINTS
   ========================================= */

static void draw_viewpoint(GSGLOBAL *gs, int index)
{
    float sx = view_x[index] - camera_x;

    if(sx < -140.0f || sx > SCREEN_W + 140.0f)
        return;

    float base = ground_y(view_x[index]);

    u64 wood = GS_SETREG_RGBAQ(148, 82, 58, 0x80, 0);
    u64 wood_dark = GS_SETREG_RGBAQ(104, 54, 40, 0x80, 0);
    u64 roof = GS_SETREG_RGBAQ(78, 62, 50, 0x80, 0);
    u64 done = GS_SETREG_RGBAQ(90, 210, 120, 0x80, 0);
    u64 todo = GS_SETREG_RGBAQ(254, 222, 120, 0x80, 0);

    /* Torii gate */
    rect(gs, sx - 52.0f, base - 108.0f, sx - 42.0f, base, wood);
    rect(gs, sx + 42.0f, base - 108.0f, sx + 52.0f, base, wood);
    rect(gs, sx - 66.0f, base - 122.0f, sx + 66.0f, base - 108.0f, wood_dark);
    rect(gs, sx - 58.0f, base - 96.0f, sx + 58.0f, base - 88.0f, wood);
    rect(gs, sx - 74.0f, base - 134.0f, sx + 74.0f, base - 122.0f, roof);

    /* Stone lantern */
    rect(gs, sx - 6.0f, base - 26.0f, sx + 6.0f, base, wood_dark);
    rect(gs, sx - 12.0f, base - 36.0f, sx + 12.0f, base - 26.0f, wood);

    /* Beacon */
    float bob = sinf(world_time * 0.06f + (float)index) * 4.0f;
    u64 beacon = view_visited[index] ? done : todo;

    rect(
        gs,
        sx - 7.0f, base - 172.0f + bob,
        sx + 7.0f, base - 148.0f + bob,
        beacon
    );

    tri(
        gs,
        sx - 14.0f, base - 150.0f + bob,
        sx + 14.0f, base - 150.0f + bob,
        sx, base - 138.0f + bob,
        beacon
    );

    if(!view_visited[index]) {
        rect(gs, sx - 2.0f, base - 148.0f + bob,
             sx + 2.0f, base - 108.0f, beacon);
    }
}

static void draw_viewpoints(GSGLOBAL *gs)
{
    for(int i=0; i<VIEW_COUNT; i++)
        draw_viewpoint(gs, i);
}

/* =========================================
   PLAYER
   ========================================= */

static void draw_player(GSGLOBAL *gs)
{
    float x = player_x - camera_x;
    float y = player_y;

    float f = (float)player_facing;
    float swing = 0.0f;

    if(player_on_ground) {
        swing = sinf(walk_anim) * (player_running ? 8.0f : 5.0f);
    }

    u64 coat = GS_SETREG_RGBAQ(52, 74, 108, 0x80, 0);
    u64 coat_dark = GS_SETREG_RGBAQ(36, 52, 80, 0x80, 0);
    u64 trousers = GS_SETREG_RGBAQ(60, 56, 62, 0x80, 0);
    u64 boots = GS_SETREG_RGBAQ(78, 52, 34, 0x80, 0);
    u64 skin = GS_SETREG_RGBAQ(232, 190, 152, 0x80, 0);
    u64 hat = GS_SETREG_RGBAQ(214, 196, 140, 0x80, 0);
    u64 bag = GS_SETREG_RGBAQ(126, 92, 58, 0x80, 0);

    /* Backpack */
    rect(gs, x - 22.0f*f, y - 62.0f, x - 8.0f*f, y - 30.0f, bag);

    /* Legs */
    rect(gs, x - 10.0f + swing * 0.3f, y - 26.0f,
         x - 2.0f + swing * 0.3f, y - 2.0f, trousers);
    rect(gs, x + 2.0f - swing * 0.3f, y - 26.0f,
         x + 10.0f - swing * 0.3f, y - 2.0f, trousers);

    /* Boots */
    rect(gs, x - 12.0f + swing * 0.3f, y - 8.0f,
         x - 1.0f + swing * 0.3f, y, boots);
    rect(gs, x + 1.0f - swing * 0.3f, y - 8.0f,
         x + 12.0f - swing * 0.3f, y, boots);

    /* Coat */
    tri(gs, x - 13.0f, y - 34.0f, x + 13.0f, y - 34.0f,
        x, y - 4.0f, coat_dark);
    rect(gs, x - 13.0f, y - 62.0f, x + 13.0f, y - 30.0f, coat);

    /* Arm */
    rect(gs, x + 5.0f*f - 4.0f - swing * 0.5f, y - 58.0f,
         x + 5.0f*f + 4.0f - swing * 0.5f, y - 34.0f, coat_dark);

    /* Head */
    rect(gs, x - 8.0f, y - 78.0f, x + 8.0f, y - 62.0f, skin);

    /* Hat */
    rect(gs, x - 14.0f, y - 84.0f, x + 14.0f, y - 78.0f, hat);
    rect(gs, x - 8.0f, y - 90.0f, x + 8.0f, y - 84.0f, hat);
}

/* =========================================
   GAME LOGIC
   ========================================= */

static void reset_game(void)
{
    player_x = 90.0f;
    player_y = support_y(player_x);
    player_vy = 0.0f;
    player_on_ground = 1;
    player_facing = 1;
    player_running = 0;
    walk_anim = 0.0f;
    water_time = 0.0f;

    camera_x = 0.0f;

    views_done = 0;
    for(int i=0; i<VIEW_COUNT; i++)
        view_visited[i] = 0;

    game_state = GAME_PLAY;
    state_timer = 0.0f;
    hint_timer = 300.0f;

    printf("[Valley Walk] New walk\n");
}

static void update_player(void)
{
    int move = 0;
    int running = 0;
    int jump_down = 0;

    if(pad_ready && padGetState(0,0) == PAD_STATE_STABLE) {
        if(!analog_requested) {
            padSetMainMode(0,0,PAD_MMODE_DUALSHOCK,PAD_MMODE_LOCK);
            analog_requested = 1;
        }

        if(padRead(0,0,&pad)) {
            if(!(pad.btns & PAD_LEFT))
                move = -1;

            if(!(pad.btns & PAD_RIGHT))
                move = 1;

            int lx = (int)pad.ljoy_h;

            if(lx > 0 && lx < 93)
                move = -1;
            else if(lx > 163)
                move = 1;

            if(!(pad.btns & PAD_R1))
                running = 1;

            if(!(pad.btns & PAD_CROSS))
                jump_down = 1;
        }
    }

    int jump_pressed = jump_down && !cross_prev;
    cross_prev = jump_down;

    player_running = running && move != 0;

    float speed = player_running ? 4.0f : 2.1f;

    if(move != 0) {
        float nx = player_x + (float)move * speed;

        /* Block a step up that is too tall, allow a step down */
        if(!player_on_ground || support_y(nx) >= player_y - 24.0f)
            player_x = nx;

        player_facing = move;
        walk_anim += player_running ? 0.34f : 0.20f;
    }
    else {
        walk_anim *= 0.85f;
    }

    if(player_x < 10.0f)
        player_x = 10.0f;

    if(player_x > WORLD_W - 10.0f)
        player_x = WORLD_W - 10.0f;

    /* Jump */
    if(jump_pressed && player_on_ground) {
        player_vy = -9.0f;
        player_on_ground = 0;
    }

    /* Gravity */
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

    /* Water hazard: stand in the river too long.
       Standing on the wooden deck is safe, the water under it is not. */
    int on_deck = player_x > BRIDGE_LEFT && player_x < BRIDGE_RIGHT &&
                  player_y < BRIDGE_Y + 4.0f;

    int in_river = over_river(player_x) && !on_deck &&
                   player_y > WATER_Y - 2.0f;

    if(in_river) {
        water_time += 1.0f;

        /* Slow current pulls the walker down stream */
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
        game_state = GAME_CAUGHT;
        state_timer = 220.0f;

        printf("[Valley Walk] Caught by the river\n");
    }

    /* Viewpoint check */
    if(game_state == GAME_PLAY && player_on_ground) {
        for(int i=0; i<VIEW_COUNT; i++) {
            if(view_visited[i])
                continue;

            if(fabsf(player_x - view_x[i]) < 34.0f) {
                view_visited[i] = 1;
                views_done++;

                printf("[Valley Walk] Viewpoint %d/%d\n",
                       views_done, VIEW_COUNT);

                if(views_done >= VIEW_COUNT) {
                    game_state = GAME_WON;
                    state_timer = 300.0f;

                    printf("[Valley Walk] Mission complete\n");
                }
            }
        }
    }
}

static void update_camera(void)
{
    float target = player_x - CAM_OFFSET;

    if(target < 0.0f)
        target = 0.0f;

    if(target > WORLD_W - SCREEN_W)
        target = WORLD_W - SCREEN_W;

    camera_x += (target - camera_x) * 0.14f;
}

static void update_state(void)
{
    world_time += 1.0f;

    if(hint_timer > 0.0f)
        hint_timer -= 1.0f;

    if(game_state == GAME_PLAY)
        return;

    state_timer -= 1.0f;

    if(state_timer <= 0.0f)
        reset_game();
}

/* =========================================
   HUD TEXT
   ========================================= */

static void draw_hud(GSGLOBAL *gs)
{
    const u64 panel = GS_SETREG_RGBAQ(14, 20, 18, 0x60, 0);
    const u64 white = GS_SETREG_RGBAQ(248, 248, 244, 0x80, 0);
    const u64 soft = GS_SETREG_RGBAQ(198, 218, 198, 0x80, 0);
    const u64 gold = GS_SETREG_RGBAQ(250, 216, 110, 0x80, 0);

    char progress[32];

    /* Title and objective */
    rect(gs, 16.0f, 16.0f, 190.0f, 74.0f, panel);
    draw_text(gs, "VALLEY WALK", 28.0f, 24.0f, 2.0f, white);

    snprintf(progress, sizeof(progress),
             "VIEWPOINTS %d/%d", views_done, VIEW_COUNT);

    draw_text(gs, progress, 28.0f, 50.0f, 2.0f, soft);

    /* Goal hint at the start */
    if(hint_timer > 0.0f && game_state == GAME_PLAY) {
        rect(gs, 168.0f, 160.0f, 474.0f, 198.0f, panel);
        draw_text_center(gs, "VISIT 3 VIEWPOINTS", 171.0f, 2.0f, gold);
    }

    /* Controls */
    rect(gs, 16.0f, 400.0f, 624.0f, 436.0f, panel);
    draw_text(
        gs,
        "D-PAD WALK   CROSS JUMP   R1 RUN",
        30.0f, 410.0f, 2.0f, soft
    );

    /* Mission result */
    if(game_state == GAME_WON) {
        rect(gs, 0.0f, 0.0f, SCREEN_W, 8.0f, gold);
        rect(gs, 0.0f, 440.0f, SCREEN_W, 448.0f, gold);
        rect(gs, 110.0f, 150.0f, 530.0f, 250.0f, panel);

        draw_text_center(gs, "MISSION COMPLETE", 172.0f, 3.0f, gold);
        draw_text_center(gs, "ALL VIEWPOINTS FOUND", 216.0f, 2.0f, white);
    }
    else if(game_state == GAME_CAUGHT) {
        u64 red = GS_SETREG_RGBAQ(206, 82, 64, 0x80, 0);

        rect(gs, 0.0f, 0.0f, SCREEN_W, 8.0f, red);
        rect(gs, 0.0f, 440.0f, SCREEN_W, 448.0f, red);
        rect(gs, 90.0f, 150.0f, 550.0f, 250.0f, panel);

        draw_text_center(gs, "CAUGHT BY THE RIVER", 172.0f, 3.0f, red);
        draw_text_center(gs, "STAY ON THE TRAIL", 216.0f, 2.0f, white);
    }
}

/* =========================================
   MAIN
   ========================================= */

int main(void)
{
    GSGLOBAL *gs = gsKit_init_global();

    if(gs == NULL)
        return 1;

    SifInitRpc(0);

    int sio = SifLoadModule("rom0:XSIO2MAN", 0, NULL);

    if(sio >= 0) {
        int pman = SifLoadModule("rom0:XPADMAN", 0, NULL);

        if(pman >= 0) {
            if(padInit(0) == 1) {
                if(padPortOpen(0,0,padBuf) != 0)
                    pad_ready = 1;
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

    gsKit_init_screen(gs);
    gsKit_mode_switch(gs, GS_PERSISTENT);

    reset_game();

    while(1) {
        if(game_state == GAME_PLAY)
            update_player();

        update_camera();
        update_state();

        gsKit_clear(gs, GS_SETREG_RGBAQ(52, 92, 132, 0x80, 0));

        draw_sky(gs);
        draw_sun(gs);
        draw_clouds(gs);
        draw_mountains(gs);
        draw_birds(gs);
        draw_hills(gs);
        draw_trees(gs);
        draw_ground(gs);
        draw_river(gs);
        draw_bridge(gs);
        draw_flowers(gs);
        draw_viewpoints(gs);
        draw_player(gs);
        draw_hud(gs);

        gsKit_queue_exec(gs);
        gsKit_sync_flip(gs);
        gsKit_queue_reset(gs->Per_Queue);
    }

    return 0;
}
