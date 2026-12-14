/* =========================================
   MUEANG ISARA - STORY AND WORLD DATA
   Areas, villagers with daily schedules,
   props and the mission chain.
   ========================================= */

#ifndef STORY_H
#define STORY_H

#define AREA_COUNT    5
#define AREA_VIEWS    3
#define VILLAGER_COUNT 12
#define MISSION_COUNT 18
#define PROP_MAX      8

/* Prop kinds */
enum {
    PROP_HERB = 0,
    PROP_LAMP = 1,
    PROP_FLOWER = 2
};

/* Mission kinds */
enum {
    M_VISIT = 0,   /* touch the area landmarks */
    M_TALK = 1,    /* talk to a villager inside a hour window */
    M_COLLECT = 2, /* pick up props of one kind in one area */
    M_ARRIVE = 3   /* reach an area */
};

typedef struct {
    const char *name;
    float width;
    int river;
    int palette;
    int open_after;
} AreaInfo;

typedef struct {
    int kind;
    float x;
    int taken;
} PropPose;

typedef struct {
    float x;
    float y;
    int visible;
    int color;
    const char *name;
    const char *activity;
} VillagerPose;

void story_init(void);
void story_tick(float px, float py, int on_ground, int area, int near_gate);

int story_area(void);
int story_area_count(void);
const AreaInfo *story_area_info(int index);
int story_area_open(int index);

int story_minutes(void);
int story_day(void);
const char *story_time_text(void);
void story_rest(int frames);

int story_villager(int index, VillagerPose *out);

int story_landmark_x(int area, int index);
int story_landmark_done(int area, int index);

int story_props(int area, PropPose *out);

const char *story_quest_title(void);
const char *story_quest_hint(void);
const char *story_quest_area(void);
int story_quest_progress(void);
int story_quest_need(void);
int story_done_count(void);
int story_total_count(void);

int story_interact(void);
const char *story_dialog(void);
int story_dialog_active(void);
void story_dialog_clear(void);

const char *story_notice(void);
int story_notice_active(void);

int story_ending_active(void);
const char *story_ending_line(int line);

int story_respawn(float *px, float *py, int *area);

#endif
