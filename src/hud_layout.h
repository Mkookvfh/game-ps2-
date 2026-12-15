/* =========================================
   MUEANG ISARA - HUD TEXT LAYOUT
   Shared pixel-font wrapping and task panel
   positions. Kept free of PS2 headers so a
   PC host check can measure every task.
   ========================================= */

#ifndef HUD_LAYOUT_H
#define HUD_LAYOUT_H

#define HUD_WRAP_STORE 8
#define HUD_LINE_CHARS 160

#define HUD_QUEST_X       396.0f
#define HUD_QUEST_W       214.0f
#define HUD_QUEST_BOTTOM  182.0f
#define HUD_TITLE_Y       60.0f
#define HUD_TITLE_SCALE   1.5f
#define HUD_HINT_SCALE    1.25f
#define HUD_NAV_SCALE     1.15f
#define HUD_TITLE_MAX_LINES 2
#define HUD_HINT_MAX_LINES  4
#define HUD_NAV_Y         132.0f
#define HUD_DOTS_Y        150.0f
#define HUD_DOT_SIZE      10.0f

typedef struct {
    int title_lines;
    int hint_lines;
    int title_fits;
    int hint_fits;
    float title_y;
    float hint_y;
    float nav_y;
    float dots_y;
    float content_bottom;
    int fits;
} QuestHudLayout;

float hud_text_width(const char *text, float scale);

/* Split at spaces and store up to max_store lines. Returns the full
   line count, even when more lines exist than max_store. */
int hud_wrap_lines(
    const char *text,
    float scale,
    float max_w,
    char lines[][HUD_LINE_CHARS],
    int max_store
);

int hud_wrap_count(const char *text, float scale, float max_w);

/* Place the title, hint, waypoint line and progress dots so they never
   overlap. fits is 0 when the text needs more lines than the panel holds. */
QuestHudLayout hud_quest_layout(const char *title, const char *hint);

#endif
