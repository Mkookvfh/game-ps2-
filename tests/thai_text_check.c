#include <stdio.h>
#include <string.h>
#include "text_layout.h"

static int fails;

static void check(int ok, const char *name)
{
    if(ok)
        printf("  ok   %s\n", name);
    else {
        printf("  FAIL %s\n", name);
        fails++;
    }
}

int main(void)
{
    const char *text = "สวัสดี";
    const char *cursor = text;
    unsigned int expected[] = {
        0x0e2a, 0x0e27, 0x0e31, 0x0e2a, 0x0e14, 0x0e35
    };
    int count = 0;
    float width = game_text_width(text, 1.0f);

    while(*cursor != '\0' && count < 6) {
        check(game_text_utf8_next(&cursor) == expected[count],
              "UTF-8 Thai codepoint is decoded");
        count++;
    }

    check(count == 6 && *cursor == '\0', "decoder consumes the whole string");
    check(width > 0.0f && width < 48.0f, "Thai text width uses glyph advances");
    check(game_text_thai_glyph(0x0e31) != NULL,
          "combining vowel has a bitmap and zero advance");
    check(game_text_advance(0x0e31) == 0.0f,
          "combining vowel does not add a character cell");
    check(game_text_thai_glyph(0x0e50) != NULL,
          "Thai digits have bitmaps");
    check((size_t)(game_text_grapheme_end("กี่") - "กี่") == strlen("กี่"),
          "Thai combining marks stay with their base");
    check((size_t)(game_text_grapheme_end("เก") - "เก") == strlen("เก"),
          "Thai pre-base vowels stay with the next consonant");

    const char *truncated = "\xe0\xb8";
    check(game_text_utf8_next(&truncated) == '?' && *truncated == '\xb8',
          "truncated UTF-8 produces a safe fallback");

    if(fails) {
        printf("%d Thai text checks failed\n", fails);
        return 1;
    }

    puts("ALL THAI TEXT CHECKS PASS");
    return 0;
}
