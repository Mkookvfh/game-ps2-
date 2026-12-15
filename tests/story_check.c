/* =========================================
   HOST CHECK FOR THE STORY CHAIN
   Runs on a PC, not on the PS2.

   Build and run:
     gcc -std=gnu99 -O1 -DSAVE_HOST_TEST -I. -Isrc \
         tests/story_check.c src/save.c src/hud_layout.c -lm -o /tmp/story_check
     /tmp/story_check
   ========================================= */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "story.h"
#include "save.h"
#include "hud_layout.h"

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

/* One real frame with L1 held: rest first, then the normal tick,
   as the game loop does it. */
static void rest1(void)
{
    story_rest(1);
    tick1();
    idle_frames++;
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

    while((hour_now() < from || hour_now() >= to) && guard-- > 0)
        rest1();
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
                    rest1();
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

                rest1();
            }

            story_interact();
        }

        /* The task may finish on the next frame, not this one */
        int settle = 400;

        while(story_done_count() == before && settle-- > 0)
            rest1();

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
}

static void fast_frame(void)
{
    story_rest(1);
    story_tick(px_now, 400.0f, 1, area_now, 0);
}

static int wrap_keeps_text(
    const char *text,
    float scale,
    float max_w,
    int *line_count
) {
    char lines[HUD_WRAP_STORE][HUD_LINE_CHARS];
    char joined[1024];
    int n = hud_wrap_lines(text, scale, max_w, lines, HUD_WRAP_STORE);

    joined[0] = '\0';

    for(int i=0; i<n && i<HUD_WRAP_STORE; i++) {
        if(i > 0)
            strncat(joined, " ", sizeof(joined) - strlen(joined) - 1);

        strncat(joined, lines[i], sizeof(joined) - strlen(joined) - 1);
    }

    *line_count = n;

    return strcmp(joined, text) == 0;
}

static void check_hud_layout(void)
{
    printf("\nHUD task layout\n");

    int bad = 0;
    int bad_text = 0;

    float min_title_hint = 1e9f;
    float min_hint_nav = 1e9f;
    float min_nav_dots = 1e9f;
    float max_bottom = 0.0f;

    for(int i=0; i<MISSION_COUNT; i++) {
        QuestHudLayout l = hud_quest_layout(missions[i].title, missions[i].hint);
        int title_count = 0;
        int hint_count = 0;

        int title_ok = wrap_keeps_text(missions[i].title, HUD_TITLE_SCALE,
                                       HUD_QUEST_W, &title_count);
        int hint_ok = wrap_keeps_text(missions[i].hint, HUD_HINT_SCALE,
                                      HUD_QUEST_W, &hint_count);

        if(!title_ok || !hint_ok || title_count != l.title_lines ||
           hint_count != l.hint_lines)
            bad_text++;

        float title_bottom = l.title_y +
                             (float)(l.title_lines - 1) * 9.0f * HUD_TITLE_SCALE +
                             7.0f * HUD_TITLE_SCALE;
        float hint_bottom = l.hint_y +
                            (float)(l.hint_lines - 1) * 9.0f * HUD_HINT_SCALE +
                            7.0f * HUD_HINT_SCALE;
        float nav_bottom = l.nav_y + 7.0f * HUD_NAV_SCALE;
        float dots_bottom = l.dots_y + HUD_DOT_SIZE;

        if(l.hint_y - title_bottom < min_title_hint)
            min_title_hint = l.hint_y - title_bottom;

        if(l.nav_y - hint_bottom < min_hint_nav)
            min_hint_nav = l.nav_y - hint_bottom;

        if(l.dots_y - nav_bottom < min_nav_dots)
            min_nav_dots = l.dots_y - nav_bottom;

        if(dots_bottom > max_bottom)
            max_bottom = dots_bottom;

        if(!l.fits || l.title_lines > HUD_TITLE_MAX_LINES ||
           l.hint_lines > HUD_HINT_MAX_LINES ||
           l.hint_y < title_bottom || l.nav_y < hint_bottom ||
           l.dots_y < nav_bottom || dots_bottom > HUD_QUEST_BOTTOM)
            bad++;
    }

    if(bad || bad_text) {
        printf("  FAIL %d tasks overlap or leave the panel, %d lose words\n",
               bad, bad_text);
        fails++;
    }
    else {
        printf("  ok   all %d full titles and hints fit the task panel\n",
               MISSION_COUNT);
        printf("  ok   smallest gaps: title-hint %.1f  hint-waypoint %.1f  waypoint-dots %.1f  bottom %.1f of %.0f\n",
               min_title_hint, min_hint_nav, min_nav_dots,
               max_bottom, HUD_QUEST_BOTTOM);
    }

    const char *long_title = "REACH THE RIVER CROSSING";
    const char *long_hint = "FOLLOW THE TRAIL PAST THE GROVE HUT";
    QuestHudLayout long_l = hud_quest_layout(long_title, long_hint);
    char lines[HUD_WRAP_STORE][HUD_LINE_CHARS];
    int n = hud_wrap_lines(long_title, HUD_TITLE_SCALE, HUD_QUEST_W,
                           lines, HUD_WRAP_STORE);

    if(long_l.title_lines != 2 || n != 2 ||
       strcmp(lines[0], "REACH THE RIVER") != 0 ||
       strcmp(lines[1], "CROSSING") != 0 ||
       long_l.hint_lines != 2 || !long_l.fits) {
        printf("  FAIL long title layout: lines %d shown %d first '%s' second '%s' fits %d\n",
               long_l.title_lines, n, lines[0], lines[1], long_l.fits);
        fails++;
    }
    else {
        printf("  ok   REACH THE RIVER CROSSING shows both full lines above the hint and waypoint\n");
    }
}

static void nav_prepare(int mission)
{
    story_init();

    for(int i=0; i<mission; i++)
        mission_done[i] = 1;

    active_mission = mission;
    cur_area = 0;
    area_now = 0;
    cur_minutes = 12 * 60;
    time_acc = 0.0f;
}

static void check_navigation(void)
{
    printf("\nNavigation waypoints\n");

    NavTarget nav;

    /* First task: the first gate is 300 px right of the walker. */
    nav_prepare(0);
    px_now = 400.0f;
    tick1();

    if(!story_nav_target(&nav) || nav.area != 0 ||
       fabsf(nav.x - 700.0f) > 0.1f || nav.dir != 1 || nav.steps != 15) {
        printf("  FAIL first task waypoint: area %d x %.0f dir %d steps %d\n",
               nav.area, nav.x, nav.dir, nav.steps);
        fails++;
    }
    else {
        printf("  ok   first task points right 15 steps to the first gate\n");
    }

    /* Touching the first gate moves the pointer to the next gate. */
    px_now = 720.0f;
    tick1();

    if(!story_nav_target(&nav) || fabsf(nav.x - 1500.0f) > 0.1f ||
       nav.dir != 1 || nav.steps != 39) {
        printf("  FAIL next gate waypoint: x %.0f dir %d steps %d\n",
               nav.x, nav.dir, nav.steps);
        fails++;
    }
    else {
        printf("  ok   a touched gate moves the waypoint to the next gate\n");
    }

    /* Behind and on the spot: a herb task does not settle on a tick. */
    nav_prepare(2);
    px_now = 1500.0f;
    tick1();
    story_nav_target(&nav);

    int behind = (nav.dir == -1 && nav.steps == 16);

    px_now = 1185.0f;
    tick1();
    story_nav_target(&nav);

    if(!behind || nav.dir != 0 || nav.steps != 0) {
        printf("  FAIL behind/here waypoint: left-ok %d dir %d steps %d\n",
               behind, nav.dir, nav.steps);
        fails++;
    }
    else {
        printf("  ok   the waypoint turns left when behind and rests at the spot\n");
    }

    /* Every task has a goal inside its own valley. */
    int bad_goals = 0;

    for(int i=0; i<MISSION_COUNT; i++) {
        nav_prepare(i);
        px_now = 60.0f;
        tick1();

        if(!story_nav_target(&nav) || nav.area != missions[i].area ||
           nav.x < 40.0f || nav.x > areas[nav.area].width - 40.0f)
            bad_goals++;

        if(missions[i].type == M_TALK) {
            int ok = 0;

            for(int s=0; s<3; s++) {
                const Slot *sl = &villagers[missions[i].villager].slot[s];

                if(sl->area == missions[i].area &&
                   sl->from <= missions[i].from && sl->to >= missions[i].to &&
                   fabsf(nav.x - sl->x) < 0.1f)
                    ok = 1;
            }

            if(!ok)
                bad_goals++;
        }
    }

    if(bad_goals) {
        printf("  FAIL %d tasks have a missing or wrong waypoint\n", bad_goals);
        fails++;
    }
    else {
        printf("  ok   all %d tasks point to a goal in their own valley\n",
               MISSION_COUNT);
    }

    /* A talk goal stays on the villager even before the hour window. */
    nav_prepare(1);
    cur_minutes = 4 * 60;
    px_now = 60.0f;
    tick1();

    if(!story_nav_target(&nav) || nav.area != 0 ||
       fabsf(nav.x - 420.0f) > 0.1f || nav.dir != 1) {
        printf("  FAIL talk goal before its hour: area %d x %.0f dir %d\n",
               nav.area, nav.x, nav.dir);
        fails++;
    }
    else {
        printf("  ok   a talk goal points to the villager before the hour\n");
    }

    /* Collect goals take the nearest wanted prop. */
    nav_prepare(2);
    px_now = 1000.0f;
    tick1();
    story_nav_target(&nav);

    int near_ok = (nav.dir == 1 && fabsf(nav.x - 1180.0f) < 0.1f &&
                   nav.steps == 9);

    px_now = 1500.0f;
    tick1();
    story_nav_target(&nav);

    if(!near_ok || nav.dir != -1 || fabsf(nav.x - 1180.0f) > 0.1f ||
       nav.steps != 16) {
        printf("  FAIL herb waypoint: near-ok %d dir %d x %.0f steps %d\n",
               near_ok, nav.dir, nav.x, nav.steps);
        fails++;
    }
    else {
        printf("  ok   a collect goal picks the nearest wanted prop\n");
    }

    /* Right and left across valley gates. */
    nav_prepare(3);
    px_now = 2800.0f;
    tick1();
    story_nav_target(&nav);

    int right_ok = (nav.area == 1 && nav.dir == 1 && nav.steps == 3 &&
                    fabsf(nav.x - 60.0f) < 0.1f);

    nav_prepare(17);
    cur_area = 1;
    area_now = 1;
    px_now = 1600.0f;
    tick1();
    story_nav_target(&nav);

    if(!right_ok || nav.area != 0 || nav.dir != -1 || nav.steps != 199 ||
       fabsf(nav.x - 420.0f) > 0.1f) {
        printf("  FAIL cross-valley waypoint: right-ok %d area %d dir %d steps %d\n",
               right_ok, nav.area, nav.dir, nav.steps);
        fails++;
    }
    else {
        printf("  ok   waypoints turn right and left across valley gates\n");
    }

    /* No waypoint when all tasks are done. */
    story_init();

    for(int i=0; i<MISSION_COUNT; i++)
        mission_done[i] = 1;

    active_mission = MISSION_COUNT - 1;

    NavTarget empty = {7, 123.0f, 1, 99};

    if(story_nav_target(&empty) || story_nav_target(NULL) ||
       empty.area != 0 || empty.steps != 0) {
        printf("  FAIL finished walk still shows a waypoint\n");
        fails++;
    }
    else {
        printf("  ok   a finished walk has no waypoint\n");
    }
}

static void check_fast_wait(void)
{
    printf("\nFast wait with L1\n");

    if(SAVE_VERSION != 3u) {
        printf("  FAIL save version changed; old cards would not load\n");
        fails++;
    }
    else {
        printf("  ok   save version stays 3, old cards still load\n");
    }

    /* One rest frame is one game minute: 60 frames is one game hour */
    story_init();
    px_now = 90.0f;
    area_now = 0;

    int min0 = story_minutes();

    for(int i=0; i<60; i++)
        fast_frame();

    if(story_minutes() != min0 + 60) {
        printf("  FAIL 60 rest frames moved %d minutes, expected 60\n",
               story_minutes() - min0);
        fails++;
    }
    else {
        printf("  ok   60 rest frames pass one game hour (1 minute a frame)\n");
    }

    /* Normal frames keep their old speed: 40 frames is one minute */
    story_init();

    int normal0 = story_minutes();

    for(int i=0; i<40; i++)
        tick1();

    if(story_minutes() != normal0 + 1) {
        printf("  FAIL normal time changed: 40 frames moved %d minutes\n",
               story_minutes() - normal0);
        fails++;
    }
    else {
        printf("  ok   normal time is unchanged (40 frames = 1 minute)\n");
    }

    /* A fast wait across midnight rolls the day, regrows props and
       asks for a save, then saves and loads that state unchanged */
    story_init();
    cur_minutes = 23 * 60 + 58;
    time_acc = 0.0f;
    cur_day = 4;
    props[0][0].taken = 1;
    story_take_save_flag();

    for(int i=0; i<3; i++)
        fast_frame();

    if(story_day() != 5 || story_minutes() != 1 ||
       props[0][0].taken != 0 || !story_take_save_flag()) {
        printf("  FAIL midnight rollover during fast wait: day %d time %02d:%02d taken %d\n",
               story_day(), story_minutes() / 60, story_minutes() % 60,
               props[0][0].taken);
        fails++;
    }
    else {
        printf("  ok   fast wait rolls the day, regrows props and sets the save flag\n");
    }

    SaveData wait_save;
    SaveData wait_back;

    story_save_to(&wait_save);
    wait_save.player_x = px_now;
    wait_save.player_facing = 1;
    wait_save.play_frames = 1234u;
    wait_save.walks = 1;
    wait_save.sound_on = 1;
    wait_save.rumble_on = 1;

    if(!save_write(&wait_save) || !save_read(&wait_back) ||
       !story_load_from(&wait_back) || story_day() != 5 ||
       story_minutes() != 1) {
        printf("  FAIL save after fast wait does not come back\n");
        fails++;
    }
    else {
        printf("  ok   day and clock after a fast wait save and load\n");
    }

    /* A talk task: hold L1 from 04:00 to the start of YAI's 06-10
       window, then talk. The window must not be skipped. */
    story_init();

    for(int i=0; i<MISSION_COUNT; i++)
        mission_done[i] = 0;

    mission_done[0] = 1;
    active_mission = 1;
    cur_area = 0;
    area_now = 0;
    px_now = 420.0f;
    cur_minutes = 4 * 60;
    time_acc = 0.0f;
    last_px = px_now;
    story_interact();

    int talk_guard = 600;

    while(hour_now() < 6 && talk_guard-- > 0)
        fast_frame();

    story_interact();

    if(!mission_done[1] || hour_now() != 6) {
        printf("  FAIL fast wait skipped the talk window: hour %d done %d\n",
               hour_now(), mission_done[1]);
        fails++;
    }
    else {
        printf("  ok   fast wait reaches a talk hour without skipping it\n");
    }

    /* A night task completes by itself during fast wait, inside its
       20-23 window and not after it. */
    story_init();

    for(int i=0; i<MISSION_COUNT; i++)
        mission_done[i] = 0;

    for(int i=0; i<24; i++)
        mission_done[i] = 1;

    active_mission = 24;
    cur_area = 1;
    area_now = 1;
    px_now = 600.0f;
    cur_minutes = 19 * 60 + 30;
    time_acc = 0.0f;

    int night_guard = 600;

    while(!mission_done[24] && night_guard-- > 0)
        fast_frame();

    if(!mission_done[24] || hour_now() < 20 || hour_now() >= 23) {
        printf("  FAIL fast wait missed the night window: hour %d done %d\n",
               hour_now(), mission_done[24]);
        fails++;
    }
    else {
        printf("  ok   fast wait completes a night task inside its window\n");
    }
}

int main(void)
{
    check_content();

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

    check_hud_layout();
    check_navigation();
    check_fast_wait();

    printf("\n%s\n", fails ? "CHECKS FAILED" : "ALL CHECKS PASS");

    return fails ? 1 : 0;
}
