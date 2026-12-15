#ifndef MUEANG_TEXT_LAYOUT_H
#define MUEANG_TEXT_LAYOUT_H

#include <stddef.h>
#include "thai_font.h"

static inline unsigned int game_text_utf8_next(const char **text)
{
    const unsigned char *p = (const unsigned char *)*text;
    unsigned int cp;
    int extra;

    if(*p < 0x80) {
        *text += 1;
        return *p;
    }

    if((*p & 0xe0) == 0xc0) {
        cp = *p & 0x1f;
        extra = 1;
    }
    else if((*p & 0xf0) == 0xe0) {
        cp = *p & 0x0f;
        extra = 2;
    }
    else if((*p & 0xf8) == 0xf0) {
        cp = *p & 0x07;
        extra = 3;
    }
    else {
        *text += 1;
        return '?';
    }

    for(int i=1; i<=extra; i++) {
        if(p[i] == '\0' || (p[i] & 0xc0) != 0x80) {
            *text += 1;
            return '?';
        }

        cp = (cp << 6) | (p[i] & 0x3f);
    }

    *text += extra + 1;
    return cp;
}

static inline const ThaiGlyph *game_text_thai_glyph(unsigned int codepoint)
{
    int lo = 0;
    int hi = (int)(sizeof(thai_glyphs) / sizeof(thai_glyphs[0])) - 1;

    while(lo <= hi) {
        int mid = lo + (hi - lo) / 2;

        if(thai_glyphs[mid].codepoint == codepoint)
            return &thai_glyphs[mid];

        if(thai_glyphs[mid].codepoint < codepoint)
            lo = mid + 1;
        else
            hi = mid - 1;
    }

    return NULL;
}

static inline float game_text_advance(unsigned int codepoint)
{
    const ThaiGlyph *glyph;

    if(codepoint < 0x80)
        return 6.0f;

    glyph = game_text_thai_glyph(codepoint);

    return glyph != NULL ? (float)glyph->advance : 6.0f;
}

static inline int game_text_is_combining(unsigned int codepoint)
{
    return codepoint == 0x0e31 || codepoint == 0x0e33 ||
           (codepoint >= 0x0e34 && codepoint <= 0x0e3a) ||
           (codepoint >= 0x0e47 && codepoint <= 0x0e4e);
}

static inline const char *game_text_grapheme_end(const char *text)
{
    const char *p = text;
    unsigned int cp = game_text_utf8_next(&p);

    if(cp >= 0x0e40 && cp <= 0x0e44 && *p != '\0')
        game_text_utf8_next(&p);

    while(*p != '\0') {
        const char *next = p;

        cp = game_text_utf8_next(&p);
        if(!game_text_is_combining(cp)) {
            p = next;
            break;
        }
    }

    return p;
}

static inline float game_text_width(const char *text, float scale)
{
    const char *p = text;
    float width = 0.0f;

    while(*p != '\0')
        width += game_text_advance(game_text_utf8_next(&p)) * scale;

    return width > 0.0f ? width - scale : 0.0f;
}

#endif
