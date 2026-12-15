/* =========================================
   HOST CHECK FOR THE STORY CHAIN
   Runs on a PC, not on the PS2.

   Build and run:
     gcc -std=gnu99 -O1 -DSAVE_HOST_TEST -I. -Isrc \
         tests/story_check.c src/save.c -lm -o /tmp/story_check
     /tmp/story_check
   ========================================= */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "story.h"
#include "save.h"
#include "text_layout.h"

/* Strip static so the check can look inside story.c */
#define static
#include "../src/story.c"
#undef static

static unsigned long frames = 0;
static unsigned long idle_frames = 0;
static int fails = 0;

static float px_now = 60.0f;
static int area_now = 0;

static void tick1(void)
{
    story_tick(px_now, 400.0f, 1, area_now, 0);
    frames++;
}

static void go_to(int target_area, float tx)
{
    int guard = 400000;

    while((area_now != target_area || fabsf(px_now - tx) > 1.0f) && guard-- > 0) {
        if(area_now != target_area) {
            int dir = (target_area > area_now) ? 1 : -1;
            float edge = (dir > 0) ? areas[area_now].width - 40.0f : 40.0f;
            float nx = px_now + 4.0f * (float)dir;

            if(dir > 0 && nx >= edge) {
                area_now++;
                px_now = 60.0f;
            }
            else if(dir < 0 && nx <= edge) {
                area_now--;
                px_now = areas[area_now].width - 60.0f;
            }
            else {
                px_now = nx;
            }
        }
        else {
            float d = tx - px_now;

            if(fabsf(d) <= 4.0f)
                px_now = tx;
            else
                px_now += (d > 0.0f) ? 4.0f : -4.0f;
        }

        tick1();
    }
}

static void wait_hour(int from, int to)
{
    int guard = 400000;

    while((hour_now() < from || hour_now() >= to) && guard-- > 0) {
        tick1();
        story_rest(1);
        frames++;
        idle_frames++;
    }
}

static int prop_left(int area, int kind, int any)
{
    int idx = -1;
    float best = 1e9f;

    for(int i=0; i<prop_count[area]; i++) {
        PropPose *p = &props[area][i];

        if(p->taken)
            continue;

        if(!any && p->kind != kind)
            continue;

        float d = fabsf(p->x - px_now);

        if(d < best) {
            best = d;
            idx = i;
        }
    }

    return idx;
}

static void walk_missions(void)
{
    int actions = 0;

    while(story_done_count() < MISSION_COUNT && actions < 200) {
        const Mission *m = &missions[active_mission];
        int before = story_done_count();

        printf("  task %2d  area %d  f=%7lu  %s\n",
               active_mission + 1, m->area, frames, m->title);

        if(m->type == M_ARRIVE) {
            go_to(m->area, 60.0f);
        }
        else if(m->type == M_VISIT) {
            for(int i=0; i<AREA_VIEWS; i++) {
                if(!(visit_mask[active_mission] & (1 << i)))
                    go_to(m->area, landmark_x[m->area][i]);
            }
        }
        else if(m->type == M_NIGHT) {
            go_to(m->area, 600.0f);
            wait_hour(m->from, m->to);
        }
        else if(m->type == M_COLLECT || m->type == M_GATHER) {
            int tries = 0;

            while(story_done_count() == before && tries++ < 40) {
                int idx = prop_left(m->area, m->target, m->type == M_GATHER);

                if(idx < 0) {
                    /* Wait for a new day: the props grow back */
                    tick1();
                    story_rest(1);
                    frames++;
                    idle_frames++;
                    continue;
                }

                go_to(m->area, props[m->area][idx].x);
                story_interact();
            }
        }
        else if(m->type == M_TALK) {
            float sx = 600.0f;

            int best = -1;

            for(int s=0; s<3; s++) {
                const Slot *sl = &villagers[m->villager].slot[s];

                if(sl->area != m->area)
                    continue;

                /* the slot that covers the task hour window best */
                if(sl->to <= m->from || sl->from >= m->to)
                    continue;

                if(best < 0 || sl->from > villagers[m->villager].slot[best].from)
                    best = s;
            }

            if(best >= 0)
                sx = villagers[m->villager].slot[best].x;

            go_to(m->area, sx);

            int guard = 400000;

            while(guard-- > 0) {
                VillagerPose vp;

                if(story_villager(m->villager, &vp) && vp.visible &&
                   fabsf(vp.x - px_now) <= 40.0f &&
                   hour_now() >= m->from && hour_now() < m->to)
                    break;

                tick1();
                story_rest(1);
                frames++;
                idle_frames++;
            }

            story_interact();
        }

        /* The task may finish on the next frame, not this one */
        int settle = 400;

        while(story_done_count() == before && settle-- > 0) {
            tick1();
            story_rest(1);
            frames++;
            idle_frames++;
        }

        if(story_done_count() == before) {
            story_interact();

            if(story_done_count() == before) {
                printf("  STUCK on task %d\n", active_mission + 1);
                fails++;
                return;
            }
        }

        actions++;
    }
}

static void check_content(void)
{
    printf("Content checks\n");

    story_init();

    for(int a=1; a<AREA_COUNT; a++) {
        if(areas[a].open_after < areas[a-1].open_after) {
            printf("FAIL: gate order at area %d\n", a);
            fails++;
        }

        if(areas[a].open_after > MISSION_COUNT) {
            printf("FAIL: gate %d needs more tasks than exist\n", a);
            fails++;
        }
    }

    for(int a=0; a<AREA_COUNT; a++) {
        if(areas[a].width < 2000.0f) {
            printf("FAIL: area %d is too short\n", a);
            fails++;
        }

        for(int v=0; v<AREA_VIEWS; v++) {
            if(landmark_x[a][v] < 60.0f || landmark_x[a][v] > areas[a].width - 60.0f) {
                printf("FAIL: landmark %d of area %d is out of reach\n", v, a);
                fails++;
            }
        }

        for(int i=0; i<prop_count[a]; i++) {
            if(props[a][i].x < 40.0f || props[a][i].x > areas[a].width - 40.0f) {
                printf("FAIL: prop %d of area %d is out of reach\n", i, a);
                fails++;
            }
        }
    }

    for(int v=0; v<VILLAGER_COUNT; v++) {
        for(int s=0; s<3; s++) {
            const Slot *sl = &villagers[v].slot[s];

            if(sl->area < 0 || sl->area >= AREA_COUNT) {
                printf("FAIL: villager %d slot %d area out of range\n", v, s);
                fails++;
            }
            else if(sl->x < 40.0f || sl->x > areas[sl->area].width - 40.0f) {
                printf("FAIL: villager %d slot %d out of reach\n", v, s);
                fails++;
            }

            if(sl->to <= sl->from) {
                printf("FAIL: villager %d slot %d hours\n", v, s);
                fails++;
            }
        }
    }

    for(int i=0; i<MISSION_COUNT; i++) {
        const Mission *m = &missions[i];

        if(m->area < 0 || m->area >= AREA_COUNT) {
            printf("FAIL: task %d area out of range\n", i + 1);
            fails++;
            continue;
        }

        if(m->type == M_TALK) {
            int ok = 0;

            if(m->villager < 0 || m->villager >= VILLAGER_COUNT) {
                printf("FAIL: task %d villager out of range\n", i + 1);
                fails++;
                continue;
            }

            for(int s=0; s<3; s++) {
                const Slot *sl = &villagers[m->villager].slot[s];

                if(sl->area != m->area)
                    continue;

                if(sl->from <= m->from && sl->to >= m->to)
                    ok = 1;
            }

            if(!ok) {
                printf("FAIL: task %d talk window has no villager\n", i + 1);
                fails++;
            }
        }
        else if(m->type == M_COLLECT) {
            int have = 0;

            for(int p=0; p<prop_count[m->area]; p++)
                if(props[m->area][p].kind == m->target)
                    have++;

            if(have < m->count) {
                printf("FAIL: task %d needs %d props, area has %d\n",
                       i + 1, m->count, have);
                fails++;
            }
        }
        else if(m->type == M_GATHER) {
            if(prop_count[m->area] < m->count) {
                printf("FAIL: task %d needs %d props\n", i + 1, m->count);
                fails++;
            }
        }
        else if(m->type == M_VISIT) {
            if(m->count > AREA_VIEWS) {
                printf("FAIL: task %d needs too many gates\n", i + 1);
                fails++;
            }
        }
        else if(m->type == M_NIGHT) {
            if(m->from >= m->to) {
                printf("FAIL: task %d hour window\n", i + 1);
                fails++;
            }
        }
    }

    printf("  tasks: %d  areas: %d  villagers: %d\n",
           MISSION_COUNT, AREA_COUNT, VILLAGER_COUNT);

    int missing = 0;
    for(int a=0; a<AREA_COUNT; a++) {
        const char *p = areas[a].name;
        while(*p != '\0') {
            unsigned int cp = game_text_utf8_next(&p);
            if(cp >= 0x80 && game_text_thai_glyph(cp) == NULL)
                missing++;
        }
    }

    for(int i=0; i<MISSION_COUNT; i++) {
        const char *texts[] = {missions[i].title, missions[i].hint};
        for(int t=0; t<2; t++) {
            const char *p = texts[t];
            while(*p != '\0') {
                unsigned int cp = game_text_utf8_next(&p);
                if(cp >= 0x80 && game_text_thai_glyph(cp) == NULL)
                    missing++;
            }
        }
    }

    for(int i=0; i<VILLAGER_COUNT; i++) {
        const Villager *v = &villagers[i];
        const char *texts[9] = {
            v->name, v->greet[0], v->greet[1], v->greet[2],
            v->bonded[0], v->bonded[1],
            v->slot[0].act, v->slot[1].act, v->slot[2].act
        };
        for(int t=0; t<9; t++) {
            const char *p = texts[t];
            while(*p != '\0') {
                unsigned int cp = game_text_utf8_next(&p);
                if(cp >= 0x80 && game_text_thai_glyph(cp) == NULL)
                    missing++;
            }
        }
    }

    for(int i=0; i<8; i++) {
        const char *p = ending_lines[i];
        while(*p != '\0') {
            unsigned int cp = game_text_utf8_next(&p);
            if(cp >= 0x80 && game_text_thai_glyph(cp) == NULL)
                missing++;
        }
    }

    if(missing != 0) {
        printf("FAIL: %d in-game Thai characters have no bitmap\n", missing);
        fails++;
    }
    else {
        printf("  all story, area and villager text has glyph coverage\n");
    }
}

static void check_bonds(void)
{
    SaveData data;
    int empty_slots = 0;

    printf("\nVillager relationships\n");
    story_init();

    for(int a=0; a<AREA_COUNT; a++)
        empty_slots += PROP_MAX - prop_count[a];

    if(empty_slots < VILLAGER_COUNT) {
        printf("FAIL: not enough unused save slots for bonds\n");
        fails++;
        return;
    }

    cur_area = 0;
    cur_day = 1;
    cur_minutes = 7 * 60;
    last_px = 420.0f;
    last_py = 400.0f;
    last_ground = 1;

    story_interact();
    if(story_villager_bond(0) != 1)
        fails++;
    story_interact();
    if(story_villager_bond(0) != 1)
        fails++;

    cur_day = 2;
    story_interact();
    if(story_villager_bond(0) != 2) {
        printf("FAIL: talking repeatedly in one day must not farm bond\n");
        fails++;
    }

    story_save_to(&data);
    story_init();
    if(!story_load_from(&data) || story_villager_bond(0) != 2) {
        printf("FAIL: villager bond did not survive a save round trip\n");
        fails++;
    }
    else {
        last_px = 420.0f;
        story_interact();
        if(story_villager_bond(0) != 2) {
            printf("FAIL: save/load allowed a second bond in the same day\n");
            fails++;
        }

        cur_day = 3;
        story_interact();
        if(story_villager_bond(0) != 3) {
            printf("FAIL: bond did not grow on a later day after loading\n");
            fails++;
        }
        else {
            printf("  daily bond limit and relationship progress survive save/load\n");
        }
    }
}

int main(void)
{
    check_content();
    check_bonds();

    printf("\nFull walk (run speed 4 px/frame, L1 rest while waiting)\n");

    story_init();

    px_now = 90.0f;
    walk_missions();

    unsigned long secs = frames / 60ul;
    unsigned long idle_secs = idle_frames / 60ul;

    printf("\n  tasks done: %d of %d\n", story_done_count(), MISSION_COUNT);
    printf("  frames: %lu  ->  %lu:%02lu measured\n",
           frames, secs / 60ul, secs % 60ul);
    printf("  waiting for hours: %lu:%02lu  walking and talking: %lu:%02lu\n",
           idle_secs / 60ul, idle_secs % 60ul,
           (secs - idle_secs) / 60ul, (secs - idle_secs) % 60ul);

    if(story_done_count() != MISSION_COUNT) {
        printf("FAIL: the task chain does not finish\n");
        fails++;
    }

    SaveData data;

    story_save_to(&data);
    data.player_x = px_now;
    data.player_facing = 1;
    data.play_frames = (unsigned int)frames;
    data.walks = 1;

    if(!save_write(&data)) {
        printf("FAIL: save_write\n");
        fails++;
    }

    SaveData back;

    if(!save_read(&back)) {
        printf("FAIL: save_read\n");
        fails++;
    }

    int day_before = story_day();
    int min_before = story_minutes();
    int done_before = story_done_count();
    int area_before = story_area();

    story_init();

    if(!story_load_from(&back)) {
        printf("FAIL: story_load_from\n");
        fails++;
    }

    printf("\nSave round trip\n");
    printf("  day %d->%d  time %02d:%02d->%02d:%02d  tasks %d->%d  area %d->%d\n",
           day_before, story_day(),
           min_before / 60, min_before % 60,
           story_minutes() / 60, story_minutes() % 60,
           done_before, story_done_count(),
           area_before, story_area());

    if(day_before != story_day() || min_before != story_minutes() ||
       done_before != story_done_count() || area_before != story_area()) {
        printf("FAIL: saved state did not restore\n");
        fails++;
    }

    /* A broken checksum must be noticed, bad values refused */
    back.check ^= 0xFFFFFFFFu;

    if(save_checksum(&back) == back.check) {
        printf("FAIL: checksum does not notice a broken save\n");
        fails++;
    }

    back.area = 999;

    if(story_load_from(&back)) {
        printf("FAIL: a save with a bad area was accepted\n");
        fails++;
    }

    printf("\n%s\n", fails ? "CHECKS FAILED" : "ALL CHECKS PASS");

    return fails ? 1 : 0;
}
