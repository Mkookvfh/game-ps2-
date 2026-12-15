/* =========================================
   MUEANG ISARA - STORY AND WORLD DATA
   Five valleys, twelve villagers with their
   own daily schedule, props and 18 missions.
   ========================================= */

#include "story.h"
#include "save.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

/* =========================================
   AREAS
   ========================================= */

static const AreaInfo areas[AREA_COUNT] = {
    {"MEADOW GATE",    2900.0f, 0, 0, 0},
    {"BAMBOO GROVE",   3200.0f, 0, 1, 3},
    {"RIVER CROSSING", 2900.0f, 1, 2, 6},
    {"MIST RIDGE",     2400.0f, 0, 3, 10},
    {"SUNSET SHRINE",  2000.0f, 0, 4, 13},
    {"PINE HOLLOW",    2600.0f, 0, 0, 17},
    {"CLOUD POOL",     2200.0f, 0, 3, 24}
};

static const float landmark_x[AREA_COUNT][AREA_VIEWS] = {
    { 700.0f, 1500.0f, 2350.0f },
    { 520.0f, 1700.0f, 2760.0f },
    { 600.0f, 1500.0f, 2500.0f },
    { 420.0f, 1300.0f, 2180.0f },
    { 340.0f, 1100.0f, 1820.0f },
    { 480.0f, 1340.0f, 2260.0f },
    { 420.0f, 1120.0f, 1900.0f }
};

static int landmark_done[AREA_COUNT][AREA_VIEWS];

/* =========================================
   VILLAGERS AND THEIR SCHEDULE
   Each slot is "from hour, to hour, area, x, activity".
   Outside every slot the villager is not on the trail.
   ========================================= */

typedef struct {
    int from;
    int to;
    int area;
    float x;
    const char *act;
} Slot;

typedef struct {
    const char *name;
    int color;
    const char *greet[3];
    Slot slot[3];
} Villager;

static const Villager villagers[VILLAGER_COUNT] = {
    {"YAI", 0,
     {"THE RIVER REMEMBERS EVERY FOOTSTEP.",
      "YOU WALK LIGHT, CHILD. GOOD.",
      "SIT WITH ME WHEN THE SUN COMES UP."},
     {{6, 10, 0,  420.0f, "AT HER HOUSE"},
      {10, 14, 0, 980.0f,  "IN THE FLOWER FIELD"},
      {14, 18, 0, 1520.0f, "AT THE WELL"}}},

    {"LHIN", 1,
     {"BAMBOO SINGS WHEN YOU CUT IT RIGHT.",
      "THE GROVE IS TALLER THAN LAST SPRING.",
      "TAKE THE LOW TRAIL. IT IS DRY."},
     {{8, 13, 1, 700.0f,  "CUTTING BAMBOO"},
      {13, 16, 1, 1500.0f, "STACKING POLES"},
      {16, 20, 1, 2150.0f, "AT THE GROVE HUT"}}},

    {"NOK", 2,
     {"LETTERS TRAVEL FASTER THAN RUMOUR.",
      "I CARRY POST BETWEEN THE VALLEYS.",
      "TWO BRIDGES DOWN AND STILL NO REST."},
     {{7, 12, 1, 420.0f,  "SETTING OFF WITH POST"},
      {12, 17, 1, 2600.0f, "ON THE FAR TRAIL"},
      {17, 20, 1, 1500.0f, "RESTING BY THE POLES"}}},

    {"SOM", 3,
     {"THE RIVER IS LOW THIS WEEK.",
      "FISH BITE BEST IN THE AFTERNOON.",
      "MIND THE CURRENT NEAR THE BROKEN DECK."},
     {{6, 11, 2, 760.0f,  "CHECKING NETS"},
      {14, 19, 2, 1520.0f, "FISHING THE RIVER"},
      {19, 22, 2, 1530.0f, "COOKING DINNER"}}},

    {"KHAM", 4,
     {"SHEEP KNOW THE MIST BEFORE WE DO.",
      "I WATCH THE SUN FROM THE TOP.",
      "COME UP AT DAWN. THE VIEW IS FREE."},
     {{5, 9, 3, 2200.0f, "WATCHING THE SUN RISE"},
      {9, 15, 3, 900.0f,  "WALKING THE SHEEP"},
      {15, 20, 3, 1500.0f, "LEADING THEM HOME"}}},

    {"MAE", 5,
     {"THE OLD GATE STILL OPENS AT DUSK.",
      "LAMPS ARE FOR GUESTS, NOT FOR FEAR.",
      "COME BACK WHEN THE SKY TURNS PINK."},
     {{6, 11, 4, 520.0f,  "SWEEPING THE GATE"},
      {11, 17, 4, 1100.0f, "KEEPING THE HALL"},
      {17, 21, 4, 1820.0f, "LIGHTING THE LAMPS"}}},

    {"BAN", 6,
     {"THE BRIDGE NEEDS THREE NEW BOARDS.",
      "GOOD WOOD, THAT GROVE UP NORTH.",
      "WAIT FOR THE PLANKS TO DRY."},
     {{8, 12, 0, 1300.0f, "FIXING THE BRIDGE RAIL"},
      {12, 17, 0, 700.0f,  "CUTTING BOARDS"},
      {17, 20, 0, 1300.0f, "SWEEPING SAWDUST"}}},

    {"PIM", 7,
     {"I SAW A BLUE BIRD TODAY!",
      "DO YOU KNOW WHERE THE WELL GOES?",
      "I AM NOT TIRED. I AM NOT."},
     {{8, 12, 0, 700.0f,  "CHASING BUTTERFLIES"},
      {12, 16, 0, 1500.0f, "PLAYING BY THE WELL"},
      {16, 19, 0, 420.0f,  "RUNNING HOME"}}},

    {"TON", 8,
     {"THE BOAT LEAKS. I BAIL IT ANYWAY.",
      "FOLK CROSS HERE WHEN THE DECK BREAKS.",
      "TIE THE ROPE TWICE. ALWAYS TWICE."},
     {{7, 12, 2, 900.0f,  "PULLING THE BOAT UP"},
      {12, 18, 2, 2400.0f, "CARRYING FOLK ACROSS"},
      {18, 21, 2, 900.0f,  "TIDYING THE ROPES"}}},

    {"DEE", 9,
     {"HERBS ANSWER BEST AT MIDDAY.",
      "THREE LEAVES, NOT FOUR. FOUR IS BITTER.",
      "THE GROVE KEEPS ITS OWN STORE."},
     {{9, 14, 1, 1050.0f, "PICKING HERBS"},
      {14, 18, 1, 2400.0f, "DRYING HERBS IN THE SUN"},
      {18, 20, 1, 1050.0f, "PACKING HER BAG"}}},

    {"FAH", 10,
     {"WOOL FROM THE RIDGE MAKES WARM CLOTH.",
      "I DYE WITH FLOWERS, NOT WITH CHEMICALS.",
      "THE WIND HERE TELLS THE WEATHER."},
     {{7, 12, 3, 600.0f,  "SPINNING WOOL"},
      {12, 17, 3, 1700.0f, "DYEING CLOTH"},
      {17, 20, 3, 600.0f,  "FOLDING THE CLOTH"}}},

    {"RIW", 11,
     {"THE DRUM IS THE VALLEY HEARTBEAT.",
      "I PLAY WHEN THE SHADOWS GROW LONG.",
      "LISTEN BEFORE YOU SPEAK."},
     {{9, 13, 4, 900.0f,  "PRACTISING THE DRUM"},
      {16, 20, 4, 1500.0f, "PLAYING AT THE TERRACE"},
      {20, 22, 4, 900.0f,  "CARRYING THE DRUM HOME"}}},

    {"SIW", 12,
     {"PINE NEEDLES SOFTEN THE PATH.",
      "I RAKED THIS HOLLOW FOR TEN YEARS.",
      "SMELL THAT? RESIN AND RAIN."},
     {{7, 12, 5, 600.0f,  "RAKING THE PINE PATH"},
      {12, 17, 5, 1600.0f, "CARRYING NEEDLES HOME"},
      {17, 21, 5, 600.0f,  "SITTING BY HER DOOR"}}},

    {"PHON", 13,
     {"THE HOLLOW IS QUIET AT NIGHT.",
      "OWLS ANSWER IF YOU WHISTLE LOW.",
      "TAKE THE NEEDLE PATH. IT IS SOFT."},
     {{6, 10, 5, 2200.0f, "WALKING THE HOLLOW EDGE"},
      {18, 23, 5, 1340.0f, "LISTENING FOR OWLS"},
      {10, 14, 5, 1340.0f, "MENDING FENCES"}}},

    {"MALI", 14,
     {"THE POOL HOLDS THE WHOLE SKY.",
      "CLOUD WATER IS COLD AND SWEET.",
      "FILL YOUR CUP BEFORE SUNSET."},
     {{8, 13, 6, 900.0f,  "FILLING WATER JARS"},
      {13, 18, 6, 1700.0f, "WASHING CLOTH AT THE POOL"},
      {18, 21, 6, 900.0f,  "WALKING THE JARS HOME"}}},

    {"CHIT", 15,
     {"I COUNT THE STARS FROM THE POOL.",
      "FORTY ONE LAST NIGHT. I CHECKED TWICE.",
      "STAY UNTIL THE MOON IS HIGH."},
     {{9, 15, 6, 420.0f,  "READING BY THE POOL"},
      {21, 24, 6, 1900.0f, "COUNTING STARS"},
      {15, 19, 6, 1120.0f, "TEACHING THE CHILDREN"}}}
};

/* =========================================
   PROPS (HERBS, LAMPS, FLOWERS)
   ========================================= */

static PropPose props[AREA_COUNT][PROP_MAX];
static int prop_count[AREA_COUNT];

static void init_props(void)
{
    int i;

    memset(props, 0, sizeof(props));
    memset(prop_count, 0, sizeof(prop_count));

    /* MEADOW */
    {
        PropPose list[] = {
            {PROP_HERB, 520.0f, 0}, {PROP_HERB, 1180.0f, 0},
            {PROP_HERB, 2050.0f, 0}, {PROP_HERB, 2600.0f, 0},
            {PROP_FLOWER, 850.0f, 0}, {PROP_FLOWER, 1750.0f, 0}
        };

        prop_count[0] = 6;
        for(i=0; i<6; i++) props[0][i] = list[i];
    }

    /* BAMBOO GROVE */
    {
        PropPose list[] = {
            {PROP_HERB, 640.0f, 0}, {PROP_HERB, 1240.0f, 0},
            {PROP_HERB, 1900.0f, 0}, {PROP_HERB, 2500.0f, 0},
            {PROP_HERB, 2900.0f, 0}, {PROP_LAMP, 2300.0f, 0}
        };

        prop_count[1] = 6;
        for(i=0; i<6; i++) props[1][i] = list[i];
    }

    /* RIVER CROSSING */
    {
        PropPose list[] = {
            {PROP_LAMP, 700.0f, 0}, {PROP_LAMP, 1180.0f, 0},
            {PROP_LAMP, 1370.0f, 0}, {PROP_LAMP, 2000.0f, 0},
            {PROP_LAMP, 2600.0f, 0}, {PROP_HERB, 2100.0f, 0},
            {PROP_HERB, 2400.0f, 0}
        };

        prop_count[2] = 7;
        for(i=0; i<7; i++) props[2][i] = list[i];
    }

    /* MIST RIDGE */
    {
        PropPose list[] = {
            {PROP_FLOWER, 500.0f, 0}, {PROP_FLOWER, 1000.0f, 0},
            {PROP_FLOWER, 1600.0f, 0}, {PROP_FLOWER, 2000.0f, 0},
            {PROP_FLOWER, 2350.0f, 0}, {PROP_HERB, 800.0f, 0},
            {PROP_HERB, 1400.0f, 0}
        };

        prop_count[3] = 7;
        for(i=0; i<7; i++) props[3][i] = list[i];
    }

    /* SUNSET SHRINE */
    {
        PropPose list[] = {
            {PROP_FLOWER, 480.0f, 0}, {PROP_FLOWER, 760.0f, 0},
            {PROP_FLOWER, 1240.0f, 0}, {PROP_FLOWER, 1560.0f, 0},
            {PROP_FLOWER, 1900.0f, 0}, {PROP_LAMP, 300.0f, 0},
            {PROP_LAMP, 1600.0f, 0}
        };

        prop_count[4] = 7;
        for(i=0; i<7; i++) props[4][i] = list[i];
    }

    /* PINE HOLLOW */
    {
        PropPose list[] = {
            {PROP_HERB, 520.0f, 0}, {PROP_HERB, 1100.0f, 0},
            {PROP_HERB, 1740.0f, 0}, {PROP_HERB, 2400.0f, 0},
            {PROP_LAMP, 700.0f, 0}, {PROP_LAMP, 2100.0f, 0},
            {PROP_FLOWER, 1450.0f, 0}, {PROP_FLOWER, 2560.0f, 0}
        };

        prop_count[5] = 8;
        for(i=0; i<8; i++) props[5][i] = list[i];
    }

    /* CLOUD POOL */
    {
        PropPose list[] = {
            {PROP_FLOWER, 460.0f, 0}, {PROP_FLOWER, 880.0f, 0},
            {PROP_FLOWER, 1300.0f, 0}, {PROP_FLOWER, 1720.0f, 0},
            {PROP_FLOWER, 2060.0f, 0}, {PROP_LAMP, 340.0f, 0},
            {PROP_LAMP, 1300.0f, 0}, {PROP_LAMP, 1900.0f, 0},
            {PROP_HERB, 1000.0f, 0}
        };

        prop_count[6] = 9;
        for(i=0; i<9; i++) props[6][i] = list[i];
    }
}

/* =========================================
   MISSIONS
   ========================================= */

typedef struct {
    int type;
    int area;
    int target;      /* landmark index or prop kind */
    int count;
    int villager;    /* villager index for M_TALK, else -1 */
    int from;
    int to;
    const char *title;
    const char *hint;
} Mission;

static const Mission missions[MISSION_COUNT] = {
    {M_VISIT, 0, 0, 3, -1, 0, 24,
     "THREE MEADOW GATES",
     "TOUCH ALL THREE GLOWING GATES IN THE MEADOW"},

    {M_TALK, 0, 0, 1, 0, 6, 10,
     "WORD WITH GRANDMA YAI",
     "YAI IS AT HER HOUSE IN THE MORNING, 06 TO 10"},

    {M_COLLECT, 0, PROP_HERB, 3, -1, 0, 24,
     "THREE MEADOW HERBS",
     "PICK 3 HERBS, THEN TAKE THEM TO YAI"},

    {M_ARRIVE, 1, 0, 1, -1, 0, 24,
     "REACH THE BAMBOO GROVE",
     "WALK TO THE FAR END OF THE MEADOW"},

    {M_TALK, 1, 0, 1, 1, 8, 13,
     "LHIN THE BAMBOO CUTTER",
     "LHIN CUTS BAMBOO FROM 08 TO 13"},

    {M_COLLECT, 1, PROP_HERB, 4, -1, 0, 24,
     "FOUR BAMBOO HERBS",
     "DEE LEFT 4 HERBS ALONG THE GROVE"},

    {M_ARRIVE, 2, 0, 1, -1, 0, 24,
     "REACH THE RIVER CROSSING",
     "FOLLOW THE TRAIL PAST THE GROVE HUT"},

    {M_VISIT, 2, 0, 3, -1, 0, 24,
     "THREE RIVER GATES",
     "TOUCH THE THREE GATES ABOVE THE WATER"},

    {M_TALK, 2, 0, 1, 3, 14, 19,
     "FISHER SOM",
     "SOM FISHES FROM 14 TO 19. MIND THE CURRENT"},

    {M_COLLECT, 2, PROP_LAMP, 3, -1, 0, 24,
     "LIGHT THREE RIVER LAMPS",
     "LIGHT 3 LAMPS ON THE TWO BANKS"},

    {M_ARRIVE, 3, 0, 1, -1, 0, 24,
     "CLIMB THE MIST RIDGE",
     "THE RIDGE TRAIL STARTS PAST THE FAR BANK"},

    {M_TALK, 3, 0, 1, 4, 5, 9,
     "SHEPHERD KHAM AT DAWN",
     "KHAM WATCHES THE SUNRISE FROM 05 TO 09"},

    {M_COLLECT, 3, PROP_FLOWER, 4, -1, 0, 24,
     "FOUR RIDGE FLOWERS",
     "FOUR FLOWERS FOR FAH AND HER DYE POT"},

    {M_ARRIVE, 4, 0, 1, -1, 0, 24,
     "FIND THE SUNSET SHRINE",
     "THE OLD GATE IS PAST THE RIDGE TOP"},

    {M_TALK, 4, 0, 1, 5, 18, 21,
     "KEEPER MAE AT DUSK",
     "MAE LIGHTS THE LAMPS FROM 18 TO 21"},

    {M_COLLECT, 4, PROP_FLOWER, 5, -1, 0, 24,
     "FIVE SHRINE FLOWERS",
     "FIVE FLOWERS FOR THE EVENING OFFERING"},

    {M_VISIT, 4, 0, 3, -1, 0, 24,
     "THREE SHRINE GATES",
     "TOUCH THE THREE GATES ON THE TERRACE"},

    {M_TALK, 0, 0, 1, 0, 6, 10,
     "SUNRISE WORD WITH YAI",
     "GO BACK TO THE MEADOW AND MEET YAI AT DAWN"},

    {M_TALK, 1, 0, 1, 2, 12, 17,
     "POSTMAN NOK ON THE FAR TRAIL",
     "NOK CARRIES POST ON THE FAR GROVE TRAIL, 12 TO 17"},

    {M_VISIT, 3, 0, 3, -1, 0, 24,
     "THE THREE RIDGE GATES AGAIN",
     "WALK THE RIDGE ONCE MORE AND TOUCH ITS GATES"},

    {M_COLLECT, 0, PROP_FLOWER, 2, -1, 0, 24,
     "TWO MEADOW FLOWERS",
     "PIM WANTS TWO FLOWERS FROM THE MEADOW"},

    {M_ARRIVE, 5, 0, 1, -1, 0, 24,
     "THE PINE HOLLOW TRAIL",
     "THE NEEDLE PATH LEAVES FROM BEHIND THE SHRINE"},

    {M_TALK, 3, 0, 1, 4, 9, 15,
     "KHAM WITH THE SHEEP",
     "KHAM WALKS THE SHEEP FROM 09 TO 15"},

    {M_GATHER, 5, 0, 5, -1, 0, 24,
     "FIVE GIFTS FROM THE HOLLOW",
     "PICK ANY FIVE HERBS, LAMPS OR FLOWERS IN THE HOLLOW"},

    {M_NIGHT, 1, 0, 1, -1, 20, 23,
     "BAMBOO AFTER DARK",
     "STAND IN THE GROVE BETWEEN 20 AND 23. LISTEN"},

    {M_TALK, 1, 0, 1, 9, 9, 14,
     "DEE IN THE HERB ROWS",
     "DEE PICKS HERBS IN THE GROVE FROM 09 TO 14"},

    {M_COLLECT, 5, PROP_LAMP, 2, -1, 0, 24,
     "TWO HOLLOW LAMPS",
     "LIGHT THE TWO PINE LAMPS FOR SIW"},

    {M_ARRIVE, 6, 0, 1, -1, 0, 24,
     "CLIMB TO THE CLOUD POOL",
     "THE POOL TRAIL RISES PAST THE HOLLOW"},

    {M_TALK, 4, 0, 1, 11, 16, 20,
     "RIW AT THE TERRACE",
     "RIW PLAYS THE DRUM FROM 16 TO 20"},

    {M_NIGHT, 4, 0, 1, -1, 21, 24,
     "LAMPS, DRUM AND STARS",
     "STAY AT THE SHRINE AFTER 21 AND WATCH THE SKY"},

    {M_GATHER, 6, 0, 4, -1, 0, 24,
     "FOUR THINGS FROM THE POOL",
     "GATHER ANY FOUR OBJECTS AROUND THE CLOUD POOL"},

    {M_TALK, 4, 0, 1, 5, 6, 11,
     "ONE MORE WORD WITH MAE",
     "MEET MAE AT THE GATE IN THE MORNING, 06 TO 11"}
};

/* =========================================
   STATE
   ========================================= */

/* One game minute is 40 time units. A normal frame adds 1 unit.
   A rest frame adds 39 more, so holding L1 adds one full game
   minute a frame: at 60 frames a second, one game hour a second. */
#define TIME_UNITS_PER_MINUTE 40.0f
#define REST_UNITS_PER_FRAME  39.0f

static int cur_area = 0;
static int cur_minutes = 6 * 60;
static int cur_day = 1;
static float time_acc = 0.0f;

static int active_mission = 0;
static int mission_done[MISSION_COUNT];
static int visit_mask[MISSION_COUNT];
static int collect_hits[MISSION_COUNT];

static float last_px = 0.0f;
static float last_py = 0.0f;
static int last_ground = 0;

static char dialog_buf[192];
static int dialog_timer = 0;

static char notice_buf[96];
static int notice_timer = 0;

static int ending = 0;
static int ending_page = 0;
static int seen_ending = 0;
static int save_wanted = 0;
static int pickup_wanted = 0;

static const char *ending_lines[8] = {
    "THE SEVEN VALLEYS WAKE",
    "YOU WALKED THE MEADOW, THE BAMBOO, THE RIVER,",
    "THE RIDGE, THE SHRINE, THE HOLLOW AND THE POOL.",
    "SIXTEEN VILLAGERS KNOW YOUR NAME NOW.",
    "THE TRAIL IS OPEN BEHIND YOU AND AHEAD.",
    "THANK YOU FOR WALKING WITH US.",
    "YOUR WALK IS SAVED ON THE MEMORY CARD.",
    "PRESS CROSS TO WALK AGAIN"
};

/* =========================================
   HELPERS
   ========================================= */

static int hour_now(void)
{
    return cur_minutes / 60;
}

static void set_notice(const char *text)
{
    snprintf(notice_buf, sizeof(notice_buf), "%s", text);
    notice_timer = 210;
}

static void add_minutes(int value)
{
    cur_minutes += value;

    while(cur_minutes >= 24 * 60) {
        cur_minutes -= 24 * 60;
        cur_day++;

        /* A new day: herbs, lamps and flowers grow back. */
        init_props();
        save_wanted = 1;
    }

    while(cur_minutes < 0) {
        cur_minutes += 24 * 60;
        cur_day--;

        if(cur_day < 1)
            cur_day = 1;
    }
}

static void complete_mission(void)
{
    if(active_mission >= MISSION_COUNT)
        return;

    mission_done[active_mission] = 1;
    save_wanted = 1;

    snprintf(notice_buf, sizeof(notice_buf), "QUEST DONE: %s",
             missions[active_mission].title);
    notice_timer = 240;

    active_mission++;

    if(active_mission >= MISSION_COUNT) {
        active_mission = MISSION_COUNT - 1;

        if(!seen_ending) {
            ending = 1;
            ending_page = 0;
            seen_ending = 1;
        }
    }
}

/* =========================================
   INIT
   ========================================= */

void story_init(void)
{
    memset(landmark_done, 0, sizeof(landmark_done));
    memset(mission_done, 0, sizeof(mission_done));
    memset(visit_mask, 0, sizeof(visit_mask));
    memset(collect_hits, 0, sizeof(collect_hits));

    init_props();

    cur_area = 0;
    cur_minutes = 6 * 60;
    cur_day = 1;
    time_acc = 0.0f;

    active_mission = 0;
    dialog_timer = 0;
    notice_timer = 0;
    ending = 0;
    ending_page = 0;
    seen_ending = 0;
    save_wanted = 0;
    pickup_wanted = 0;

    last_px = 0.0f;
    last_py = 0.0f;
    last_ground = 1;
}

/* =========================================
   QUERIES
   ========================================= */

int story_area(void)
{
    return cur_area;
}

int story_area_count(void)
{
    return AREA_COUNT;
}

const AreaInfo *story_area_info(int index)
{
    if(index < 0 || index >= AREA_COUNT)
        return &areas[0];

    return &areas[index];
}

int story_done_count(void)
{
    int total = 0;

    for(int i=0; i<MISSION_COUNT; i++)
        total += mission_done[i];

    return total;
}

int story_total_count(void)
{
    return MISSION_COUNT;
}

int story_task_count(void)
{
    return MISSION_COUNT;
}

const char *story_task_title_at(int index)
{
    if(index < 0 || index >= MISSION_COUNT)
        return "";

    return missions[index].title;
}

int story_task_done_at(int index)
{
    if(index < 0 || index >= MISSION_COUNT)
        return 0;

    return mission_done[index];
}

int story_task_area_at(int index)
{
    if(index < 0 || index >= MISSION_COUNT)
        return 0;

    return missions[index].area;
}

int story_area_task_done(int area)
{
    int total = 0;

    for(int i=0; i<MISSION_COUNT; i++) {
        if(missions[i].area == area && mission_done[i])
            total++;
    }

    return total;
}

int story_area_task_total(int area)
{
    int total = 0;

    for(int i=0; i<MISSION_COUNT; i++) {
        if(missions[i].area == area)
            total++;
    }

    return total;
}

int story_area_open(int index)
{
    if(index <= 0)
        return 1;

    if(index >= AREA_COUNT)
        return 0;

    return story_done_count() >= areas[index].open_after;
}

int story_minutes(void)
{
    return cur_minutes;
}

int story_day(void)
{
    return cur_day;
}

static char story_time_buf[32];

const char *story_time_text(void)
{
    snprintf(story_time_buf, sizeof(story_time_buf), "DAY %d  %02d:%02d",
             cur_day, hour_now(), cur_minutes % 60);

    return story_time_buf;
}

void story_rest(int frames)
{
    /* L1 held: pass the hours fast, in whole minutes, so villager
       hours, quest windows, day rollover and prop regrowth all stay
       in step with the normal clock. */
    if(frames <= 0)
        return;

    time_acc += (float)frames * REST_UNITS_PER_FRAME;

    while(time_acc >= TIME_UNITS_PER_MINUTE) {
        time_acc -= TIME_UNITS_PER_MINUTE;
        add_minutes(1);
    }
}

int story_villager(int index, VillagerPose *out)
{
    if(index < 0 || index >= VILLAGER_COUNT || out == NULL)
        return 0;

    const Villager *v = &villagers[index];
    int hour = hour_now();

    out->visible = 0;
    out->name = v->name;
    out->activity = "";
    out->color = v->color;
    out->x = 0.0f;
    out->y = 0.0f;

    for(int i=0; i<3; i++) {
        const Slot *s = &v->slot[i];

        if(s->to <= s->from)
            continue;

        if(hour < s->from || hour >= s->to)
            continue;

        if(s->area != cur_area)
            continue;

        out->visible = 1;
        out->x = s->x;
        out->activity = s->act;

        return 1;
    }

    return 0;
}

int story_landmark_x(int area, int index)
{
    if(area < 0 || area >= AREA_COUNT || index < 0 || index >= AREA_VIEWS)
        return 0;

    return (int)landmark_x[area][index];
}

int story_landmark_done(int area, int index)
{
    if(area < 0 || area >= AREA_COUNT || index < 0 || index >= AREA_VIEWS)
        return 0;

    return landmark_done[area][index];
}

int story_props(int area, PropPose *out)
{
    if(area < 0 || area >= AREA_COUNT || out == NULL)
        return 0;

    int count = prop_count[area];

    if(count > PROP_MAX)
        count = PROP_MAX;

    for(int i=0; i<count; i++)
        out[i] = props[area][i];

    return count;
}

int story_prop_done(int area, int kind)
{
    if(area < 0 || area >= AREA_COUNT)
        return 0;

    int taken = 0;

    for(int i=0; i<prop_count[area]; i++) {
        if(props[area][i].kind == kind && props[area][i].taken)
            taken++;
    }

    return taken;
}

/* =========================================
   QUEST TEXT
   ========================================= */

const char *story_quest_title(void)
{
    if(story_done_count() >= MISSION_COUNT)
        return "THE VALLEY IS YOURS";

    return missions[active_mission].title;
}

const char *story_quest_hint(void)
{
    if(story_done_count() >= MISSION_COUNT)
        return "REST AND WATCH A SUNRISE";

    return missions[active_mission].hint;
}

const char *story_quest_area(void)
{
    if(story_done_count() >= MISSION_COUNT)
        return areas[cur_area].name;

    return areas[missions[active_mission].area].name;
}

int story_quest_need(void)
{
    if(story_done_count() >= MISSION_COUNT)
        return 0;

    return missions[active_mission].count;
}

int story_quest_progress(void)
{
    if(story_done_count() >= MISSION_COUNT)
        return 0;

    const Mission *m = &missions[active_mission];

    if(m->type == M_VISIT) {
        int bits = 0;
        int mask = visit_mask[active_mission];

        for(int i=0; i<AREA_VIEWS; i++) {
            if(mask & (1 << i))
                bits++;
        }

        return bits;
    }

    if(m->type == M_COLLECT || m->type == M_GATHER)
        return collect_hits[active_mission];

    return 0;
}

/* =========================================
   NAVIGATION HELPER
   ========================================= */

/* One trail coordinate: crossing a valley gate costs no distance. */
static float trail_position(int area, float x)
{
    float pos = 0.0f;

    if(area < 0) area = 0;
    if(area >= AREA_COUNT) area = AREA_COUNT - 1;

    for(int i=0; i<area; i++)
        pos += areas[i].width - 100.0f;

    return pos + x;
}

static float nav_goal_x(const Mission *m)
{
    int a = m->area;

    if(m->type == M_VISIT) {
        for(int i=0; i<AREA_VIEWS; i++) {
            if(!(visit_mask[active_mission] & (1 << i)))
                return landmark_x[a][i];
        }

        return 60.0f;
    }

    if(m->type == M_COLLECT || m->type == M_GATHER) {
        float from_x = (cur_area == a) ? last_px : 60.0f;
        float best_x = 60.0f;
        float best_d = 1e9f;
        int found = 0;

        for(int i=0; i<prop_count[a]; i++) {
            const PropPose *p = &props[a][i];

            if(p->taken)
                continue;

            if(m->type == M_COLLECT && p->kind != m->target)
                continue;

            float d = fabsf(p->x - from_x);

            if(!found || d < best_d - 0.001f ||
               (fabsf(d - best_d) <= 0.001f && p->x < best_x)) {
                found = 1;
                best_d = d;
                best_x = p->x;
            }
        }

        return found ? best_x : 60.0f;
    }

    if(m->type == M_TALK) {
        if(m->villager < 0 || m->villager >= VILLAGER_COUNT)
            return 60.0f;

        const Villager *v = &villagers[m->villager];

        /* Prefer the slot that covers this task's hour window. */
        for(int s=0; s<3; s++) {
            const Slot *sl = &v->slot[s];

            if(sl->area == a && sl->from <= m->from && sl->to >= m->to)
                return sl->x;
        }

        for(int s=0; s<3; s++) {
            if(v->slot[s].area == a)
                return v->slot[s].x;
        }

        return 60.0f;
    }

    if(m->type == M_NIGHT)
        return areas[a].width * 0.5f;

    /* M_ARRIVE: the entrance of the next valley */
    return 60.0f;
}

int story_nav_target(NavTarget *out)
{
    if(out == NULL)
        return 0;

    memset(out, 0, sizeof(*out));

    if(story_done_count() >= MISSION_COUNT)
        return 0;

    const Mission *m = &missions[active_mission];
    int area = m->area;

    if(area < 0 || area >= AREA_COUNT)
        return 0;

    float x = nav_goal_x(m);

    if(x < 20.0f) x = 20.0f;
    if(x > areas[area].width - 20.0f) x = areas[area].width - 20.0f;

    int dir = 0;

    if(area > cur_area)
        dir = 1;
    else if(area < cur_area)
        dir = -1;
    else if(x - last_px > 24.0f)
        dir = 1;
    else if(x - last_px < -24.0f)
        dir = -1;

    float dist = fabsf(trail_position(area, x) -
                       trail_position(cur_area, last_px));
    int steps = (int)((dist + 10.0f) / 20.0f);

    if(dir == 0)
        steps = 0;
    else if(steps < 1)
        steps = 1;

    out->area = area;
    out->x = x;
    out->dir = dir;
    out->steps = steps;

    return 1;
}

/* =========================================
   DIALOG AND INTERACTION
   ========================================= */

static void say(const char *name, const char *text)
{
    snprintf(dialog_buf, sizeof(dialog_buf), "%s: %s", name, text);
    dialog_timer = 300;
}

int story_dialog_active(void)
{
    return dialog_timer > 0;
}

const char *story_dialog(void)
{
    return dialog_buf;
}

void story_dialog_clear(void)
{
    dialog_timer = 0;
}

const char *story_notice(void)
{
    return notice_buf;
}

int story_notice_active(void)
{
    return notice_timer > 0;
}

void story_notice_set(const char *text)
{
    set_notice(text);
}

int story_take_save_flag(void)
{
    if(!save_wanted)
        return 0;

    save_wanted = 0;

    return 1;
}

int story_take_pickup_flag(void)
{
    if(!pickup_wanted)
        return 0;

    pickup_wanted = 0;

    return 1;
}

int story_interact(void)
{
    const Mission *m = NULL;

    if(story_done_count() < MISSION_COUNT)
        m = &missions[active_mission];

    /* 1. A prop this task asks for wins over talk */
    int area = cur_area;

    for(int i=0; i<prop_count[area]; i++) {
        PropPose *p = &props[area][i];

        if(p->taken || fabsf(p->x - last_px) > 34.0f)
            continue;

        int wanted = (m != NULL && m->area == area) &&
                     ((m->type == M_COLLECT && m->target == p->kind) ||
                      m->type == M_GATHER);

        if(!wanted)
            continue;

        p->taken = 1;
        collect_hits[active_mission]++;
        pickup_wanted = 1;

        set_notice("PICKED UP");
        dialog_timer = 0;

        if(collect_hits[active_mission] >= m->count)
            complete_mission();

        return 1;
    }

    /* 2. Villager close by */
    for(int i=0; i<VILLAGER_COUNT; i++) {
        VillagerPose pose;

        if(!story_villager(i, &pose) || !pose.visible)
            continue;

        if(fabsf(pose.x - last_px) > 48.0f)
            continue;

        const Villager *v = &villagers[i];
        int line = (cur_day + i) % 3;

        say(v->name, v->greet[line]);

        if(m != NULL && m->type == M_TALK && m->villager == i) {
            if(hour_now() >= m->from && hour_now() < m->to) {
                say(v->name, "GOOD. THE TASK IS DONE.");
                complete_mission();
            }
            else {
                set_notice("WRONG HOUR. HOLD L1 TO WAIT FAST");
            }
        }

        return 1;
    }

    /* 3. A prop this task does not need */
    for(int i=0; i<prop_count[area]; i++) {
        PropPose *p = &props[area][i];

        if(p->taken || fabsf(p->x - last_px) > 34.0f)
            continue;

        set_notice("NOT NEEDED FOR THIS TASK");
        return 1;
    }

    /* 4. Landmark: info only */
    for(int i=0; i<AREA_VIEWS; i++) {
        if(fabsf(landmark_x[area][i] - last_px) > 40.0f)
            continue;

        if(landmark_done[area][i])
            say("GATE", "THIS ONE ALREADY KNOWS YOU.");
        else
            say("GATE", "TOUCH IT AND THE VALLEY MARKS IT.");

        return 1;
    }

    return 0;
}

/* =========================================
   ENDING
   ========================================= */

int story_ending_active(void)
{
    return ending;
}

const char *story_ending_line(int line)
{
    if(line < 0 || line >= 8)
        return "";

    return ending_lines[line];
}

void story_ending_clear(void)
{
    ending = 0;
    ending_page = 0;
}

/* =========================================
   RESPAWN
   ========================================= */

int story_respawn(float *px, float *py, int *area)
{
    add_minutes(-10);

    if(px != NULL) *px = 60.0f;
    if(py != NULL) *py = 0.0f;
    if(area != NULL) *area = cur_area;

    return 1;
}

/* =========================================
   TICK
   ========================================= */

void story_tick(float px, float py, int on_ground, int area, int near_gate)
{
    last_px = px;
    last_py = py;
    last_ground = on_ground;

    if(area < 0) area = 0;
    if(area >= AREA_COUNT) area = AREA_COUNT - 1;
    cur_area = area;

    /* Time: one game minute every 40 frames */
    time_acc += 1.0f;

    while(time_acc >= TIME_UNITS_PER_MINUTE) {
        time_acc -= TIME_UNITS_PER_MINUTE;
        add_minutes(1);
    }

    if(dialog_timer > 0)
        dialog_timer--;

    if(notice_timer > 0)
        notice_timer--;

    if(ending)
        return;

    if(story_done_count() >= MISSION_COUNT)
        return;

    Mission *m = (Mission *)&missions[active_mission];

    /* Landmarks light up on touch in any area */
    for(int i=0; i<AREA_VIEWS; i++) {
        if(fabsf(landmark_x[cur_area][i] - px) < 34.0f && on_ground)
            landmark_done[cur_area][i] = 1;
    }

    if(m->type == M_ARRIVE) {
        if(cur_area == m->area)
            complete_mission();

        return;
    }

    if(m->type == M_NIGHT) {
        if(cur_area == m->area && on_ground &&
           hour_now() >= m->from && hour_now() < m->to)
            complete_mission();

        return;
    }

    if(m->type == M_GATHER) {
        if(cur_area == m->area && collect_hits[active_mission] >= m->count)
            complete_mission();

        return;
    }

    if(m->type == M_VISIT) {
        if(cur_area != m->area)
            return;

        for(int i=0; i<AREA_VIEWS; i++) {
            if(fabsf(landmark_x[cur_area][i] - px) < 34.0f && on_ground)
                visit_mask[active_mission] |= (1 << i);
        }

        int bits = 0;

        for(int i=0; i<AREA_VIEWS; i++) {
            if(visit_mask[active_mission] & (1 << i))
                bits++;
        }

        if(bits >= m->count)
            complete_mission();

        return;
    }

    (void)near_gate;
    (void)last_ground;
    (void)last_py;
}

/* =========================================
   SAVE SNAPSHOT
   ========================================= */

void story_save_to(SaveData *data)
{
    if(data == NULL)
        return;

    memset(data, 0, sizeof(*data));

    data->area = cur_area;
    data->minutes = cur_minutes;
    data->day = cur_day;
    data->active_mission = active_mission;
    data->seen_ending = seen_ending;

    memcpy(data->done, mission_done, sizeof(mission_done));
    memcpy(data->visit, visit_mask, sizeof(visit_mask));
    memcpy(data->collect, collect_hits, sizeof(collect_hits));
    memcpy(data->landmark, landmark_done, sizeof(landmark_done));

    for(int a=0; a<AREA_COUNT; a++) {
        for(int i=0; i<prop_count[a] && i<PROP_MAX; i++)
            data->prop_taken[a][i] = props[a][i].taken ? 1 : 0;
    }
}

int story_load_from(const SaveData *data)
{
    if(data == NULL)
        return 0;

    if(data->area < 0 || data->area >= AREA_COUNT)
        return 0;

    if(data->active_mission < 0 || data->active_mission >= MISSION_COUNT)
        return 0;

    if(data->day < 1)
        return 0;

    if(data->minutes < 0 || data->minutes >= 24 * 60)
        return 0;

    init_props();

    cur_area = data->area;
    cur_minutes = data->minutes;
    cur_day = data->day;
    time_acc = 0.0f;

    active_mission = data->active_mission;
    seen_ending = data->seen_ending;
    ending = 0;
    ending_page = 0;
    save_wanted = 0;
    pickup_wanted = 0;
    dialog_timer = 0;
    notice_timer = 0;

    memcpy(mission_done, data->done, sizeof(mission_done));
    memcpy(visit_mask, data->visit, sizeof(visit_mask));
    memcpy(collect_hits, data->collect, sizeof(collect_hits));
    memcpy(landmark_done, data->landmark, sizeof(landmark_done));

    for(int i=0; i<MISSION_COUNT; i++) {
        mission_done[i] = mission_done[i] ? 1 : 0;
        visit_mask[i] = visit_mask[i] & 7;

        if(collect_hits[i] < 0 || collect_hits[i] > missions[i].count)
            collect_hits[i] = 0;
    }

    for(int a=0; a<AREA_COUNT; a++) {
        for(int v=0; v<AREA_VIEWS; v++)
            landmark_done[a][v] = landmark_done[a][v] ? 1 : 0;

        for(int i=0; i<prop_count[a] && i<PROP_MAX; i++)
            props[a][i].taken = data->prop_taken[a][i] ? 1 : 0;
    }

    last_px = 0.0f;
    last_py = 0.0f;
    last_ground = 1;

    return 1;
}
