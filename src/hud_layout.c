/* =========================================
   MUEANG ISARA - HUD TEXT LAYOUT
   ========================================= */

#include "hud_layout.h"
#include <stdio.h>
#include <string.h>

float hud_text_width(const char *text, float scale)
{
    int len = text ? (int)strlen(text) : 0;

    if(len <= 0)
        return 0.0f;

    return (float)len * 6.0f * scale - scale;
}

int hud_wrap_lines(
    const char *text,
    float scale,
    float max_w,
    char lines[][HUD_LINE_CHARS],
    int max_store
)
{
    char word[64];
    char linebuf[HUD_LINE_CHARS];

    int wi = 0;
    int li = 0;
    int count = 1;

    if(text == NULL)
        text = "";

    linebuf[0] = '\0';

    for(int i=0; ; i++) {
        char c = text[i];

        if(c != ' ' && c != '\0' && wi < 63) {
            word[wi++] = c;
            continue;
        }

        word[wi] = '\0';

        if(wi > 0) {
            float test_w;

            if(li == 0)
                test_w = hud_text_width(word, scale);
            else
                test_w = (float)(li + 1 + wi) * 6.0f * scale - scale;

            if(test_w > max_w && li > 0) {
                if(lines != NULL && count - 1 < max_store)
                    snprintf(lines[count - 1], HUD_LINE_CHARS, "%s", linebuf);

                count++;
                snprintf(linebuf, sizeof(linebuf), "%s", word);
                li = (int)strlen(linebuf);
            }
            else if(li == 0) {
                snprintf(linebuf, sizeof(linebuf), "%s", word);
                li = (int)strlen(linebuf);
            }
            else if(li + 1 + wi < HUD_LINE_CHARS) {
                linebuf[li++] = ' ';
                memcpy(linebuf + li, word, (size_t)wi + 1);
                li += wi;
            }

            wi = 0;
        }

        if(c == '\0')
            break;
    }

    if(lines != NULL && count - 1 < max_store)
        snprintf(lines[count - 1], HUD_LINE_CHARS, "%s", linebuf);

    return count;
}

int hud_wrap_count(const char *text, float scale, float max_w)
{
    return hud_wrap_lines(text, scale, max_w, NULL, 0);
}

QuestHudLayout hud_quest_layout(const char *title, const char *hint)
{
    QuestHudLayout layout;

    memset(&layout, 0, sizeof(layout));

    const float hint_step = 9.0f * HUD_HINT_SCALE;
    const float hint_h = 7.0f * HUD_HINT_SCALE;
    const float nav_h = 7.0f * HUD_NAV_SCALE;

    layout.title_y = HUD_TITLE_Y;
    layout.title_lines = hud_wrap_count(title, HUD_TITLE_SCALE, HUD_QUEST_W);
    layout.hint_lines = hud_wrap_count(hint, HUD_HINT_SCALE, HUD_QUEST_W);

    if(layout.title_lines < 1)
        layout.title_lines = 1;

    if(layout.hint_lines < 1)
        layout.hint_lines = 1;

    /* One title line keeps the old hint row. Each extra title line
       pushes the hint down by one row before the text can touch. */
    layout.hint_y = HUD_TITLE_Y + 22.0f +
                    (float)(layout.title_lines - 1) * 14.0f;

    float hint_bottom = layout.hint_y +
                        (float)(layout.hint_lines - 1) * hint_step + hint_h;

    layout.nav_y = HUD_NAV_Y;

    if(layout.nav_y < hint_bottom + 6.0f)
        layout.nav_y = hint_bottom + 6.0f;

    float nav_bottom = layout.nav_y + nav_h;

    layout.dots_y = HUD_DOTS_Y;

    if(layout.dots_y < nav_bottom + 6.0f)
        layout.dots_y = nav_bottom + 6.0f;

    layout.content_bottom = layout.dots_y + HUD_DOT_SIZE;
    layout.title_fits = layout.title_lines <= HUD_TITLE_MAX_LINES;
    layout.hint_fits = layout.hint_lines <= HUD_HINT_MAX_LINES;
    layout.fits = layout.title_fits && layout.hint_fits &&
                  layout.content_bottom <= HUD_QUEST_BOTTOM - 8.0f;

    return layout;
}
