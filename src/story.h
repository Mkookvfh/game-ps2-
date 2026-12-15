/* =========================================
   MUEANG ISARA - STORY AND WORLD DATA
   Areas, villagers with daily schedules,
   props and the mission chain.
   ========================================= */

#ifndef STORY_H
#define STORY_H

#define AREA_COUNT     7
#define AREA_VIEWS     3
#define VILLAGER_COUNT 16
#define MISSION_COUNT  32
#define PROP_MAX       10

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
    M_ARRIVE = 3,  /* reach an area */
    M_NIGHT = 4,   /* stand in an area inside a hour window */
    M_GATHER = 5   /* pick up any props in one area */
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
/* Hold L1: one call a frame passes time at one game minute a frame.
   Day rollover, prop regrowth and the save flag still run as usual. */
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

/* Navigation helper: where the current task wants you to go next.
   steps counts 20 trail units each along the valley order. */
typedef struct {
    int area;
    float x;
    int dir;    /* -1 left, 0 at the spot, 1 right */
    int steps;
} NavTarget;

/* Returns 1 and fills out while a task is active, 0 when all are done. */
int story_nav_target(NavTarget *out);

int story_done_count(void);
int story_total_count(void);

/* Task list for the field journal */
int story_task_count(void);
const char *story_task_title_at(int index);
int story_task_done_at(int index);
int story_task_area_at(int index);
int story_area_task_done(int area);
int story_area_task_total(int area);

int story_interact(void);
const char *story_dialog(void);
int story_dialog_active(void);
void story_dialog_clear(void);

const char *story_notice(void);
int story_notice_active(void);
void story_notice_set(const char *text);

/* Set when progress changed and should reach the memory card. */
int story_take_save_flag(void);

/* Set when the last action picked up a herb, lamp or flower. */
int story_take_pickup_flag(void);

int story_ending_active(void);
const char *story_ending_line(int line);
void story_ending_clear(void);

int story_respawn(float *px, float *py, int *area);

#endif
