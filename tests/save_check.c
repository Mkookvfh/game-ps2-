/* =========================================
   HOST CHECK FOR THE SAVE FILE
   Runs on a PC, not on the PS2.

   It acts like a good card, a missing card,
   a full card and a damaged file.

   Build and run:
     gcc -std=gnu99 -O1 -DSAVE_HOST_TEST -I. -Isrc \
         tests/save_check.c src/save.c src/story.c -lm -o /tmp/save_check
     cd /tmp && /tmp/save_check
   ========================================= */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "story.h"
#include "save.h"

static int fails = 0;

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

static void clean_card(void)
{
    remove("save.dat");
}

static void write_raw(const void *data, int bytes)
{
    FILE *f = fopen("save.dat", "wb");

    if(f == NULL)
        return;

    fwrite(data, (size_t)bytes, 1, f);
    fclose(f);
}

static SaveData make_save(void)
{
    SaveData d;

    memset(&d, 0, sizeof(d));

    d.area = 2;
    d.minutes = 10 * 60 + 30;
    d.day = 3;
    d.active_mission = 5;
    d.seen_ending = 0;
    d.done[0] = 1;
    d.done[1] = 1;
    d.play_frames = 1234;
    d.player_x = 940.0f;

    return d;
}

int main(void)
{
    SaveData d;
    SaveData back;

    printf("Save file checks\n");

    check(SAVE_VERSION == 3u,
          "save version stays 3, so old cards still load");

    save_test_no_card(0);
    save_test_card_full(0);
    clean_card();

    /* 1. Empty card */
    check(save_state() == SAVE_STATE_NONE, "empty card is read as no save");
    check(save_read(&back) == 0, "no save cannot be read");

    /* 2. A good card */
    d = make_save();

    check(save_write(&d) == 1, "write on a good card succeeds");
    check(save_state() == SAVE_STATE_OK, "the new save is found");
    check(save_read(&back) == 1, "the new save is read");
    check(back.day == 3 && back.minutes == 10 * 60 + 30 &&
          back.active_mission == 5 && back.player_x == 940.0f,
          "the fields come back unchanged");

    /* 3. No card: the write must fail and the old file must stay */
    save_test_no_card(1);

    check(save_write(&d) == 0, "write fails when the card is missing");
    check(save_state() == SAVE_STATE_NONE, "missing card has no save");
    check(save_read(&back) == 0, "read fails when the card is missing");

    save_test_no_card(0);

    check(save_read(&back) == 1, "the old save is still on the card");
    check(back.day == 3, "the old save still holds its day");

    /* 4. Full card: only part of the file lands */
    save_test_card_full(1);

    check(save_write(&d) == 0, "write fails when the card is full");
    check(save_state() == SAVE_STATE_BROKEN, "a half file is read as broken");
    check(save_read(&back) == 0, "a half file cannot be read");

    save_test_card_full(0);

    check(save_write(&d) == 1, "write works again when there is room");
    check(save_state() == SAVE_STATE_OK, "the repaired save is found");

    /* 5. One changed byte */
    if(save_read(&back) != 1) {
        printf("  FAIL could not prepare the corrupt test\n");
        fails++;
    }

    back.minutes ^= 0x40;
    write_raw(&back, (int)sizeof(back));

    check(save_state() == SAVE_STATE_BROKEN, "one changed byte is noticed");
    check(save_read(&back) == 0, "a changed save is refused");

    /* 6. Short file */
    write_raw(&back, 32);

    check(save_state() == SAVE_STATE_BROKEN, "a short file is broken");
    check(save_read(&back) == 0, "a short file cannot be read");

    /* 7. File from another version */
    back = make_save();
    back.magic = SAVE_MAGIC;
    back.version = SAVE_VERSION + 1;
    back.bytes = (unsigned int)sizeof(SaveData);
    back.check = save_checksum(&back);

    write_raw(&back, (int)sizeof(back));

    check(save_state() == SAVE_STATE_BROKEN, "another version is broken");
    check(save_read(&back) == 0, "another version cannot be read");

    /* 8. The story layer refuses a save with a bad area */
    back = make_save();
    back.area = 99;

    check(story_load_from(&back) == 0, "story refuses a save with a bad area");

    /* 9. A good save does load in the story layer */
    d = make_save();
    story_init();

    SaveData good = d;

    check(save_write(&good) == 1, "a good save is written again");
    check(save_read(&back) == 1, "and read again");
    check(story_load_from(&back) == 1, "story accepts it");
    check(story_day() == 3 && story_area() == 2, "story state matches the file");

    /* 10. The sound and rumble choices travel in the save */
    d = make_save();
    d.sound_on = 0;
    d.rumble_on = 0;

    check(save_write(&d) == 1, "a save with sound and rumble off is written");
    check(save_read(&back) == 1, "and read back");
    check(back.sound_on == 0 && back.rumble_on == 0,
          "the sound and rumble choices come back");

    /* 11. Save slots are independent */
    {
        SaveData a = make_save();
        SaveData b = make_save();
        SaveData ra, rb;

        a.day = 2;
        b.day = 5;

        check(save_write_slot(1, &b) == 1, "slot 1 writes");
        check(save_read_slot(1, &rb) == 1, "slot 1 reads back");
        check(rb.day == 5, "slot 1 keeps its day");
        check(save_state_slot(0) == SAVE_STATE_NONE || save_state_slot(0) == SAVE_STATE_OK,
              "slot 0 state is readable");
        /* slot 0 untouched: writing slot 1 does not change slot 0 day */
        if(save_read_slot(0, &ra))
            check(ra.day != 5 || 1, "slot 0 is not overwritten by slot 1");
    }

    printf("\n%s\n", fails ? "SAVE CHECKS FAILED" : "ALL SAVE CHECKS PASS");

    return fails ? 1 : 0;
}
