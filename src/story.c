/* =========================================
   MUEANG ISARA - STORY AND WORLD DATA
   Seven valleys, sixteen villagers and
   thirty-two linked tasks.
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
    {"ทุ่งประตู",       2900.0f, 0, 0, 0},
    {"ป่าไผ่",          3200.0f, 0, 1, 3},
    {"ลำน้ำข้ามฝั่ง",   2900.0f, 1, 2, 6},
    {"สันเขาหมอก",      2400.0f, 0, 3, 10},
    {"ศาลตะวันเย็น",    2000.0f, 0, 4, 13},
    {"ป่าสนเงียบ",      2600.0f, 0, 0, 17},
    {"สระเมฆ",          2200.0f, 0, 3, 24}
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
    const char *bonded[2];
    Slot slot[3];
} Villager;

static const Villager villagers[VILLAGER_COUNT] = {
    {"ยาย", 0,
     {"สายน้ำจำทุกย่างก้าวของผู้คน",
      "เจ้าเดินอย่างแผ่วเบา ดีมาก",
      "มานั่งคุยกับย่าตอนตะวันขึ้นนะ"},
     {"ถ้าเหนื่อยก็แวะมานั่งพักกับยายได้",
      "ยายภูมิใจที่เห็นเจ้าใส่ใจผู้คน"},
     {{6, 10, 0,  420.0f, "อยู่ที่บ้าน"},
      {10, 14, 0, 980.0f,  "เก็บดอกไม้ในทุ่ง"},
      {14, 18, 0, 1520.0f, "ตักน้ำที่บ่อน้ำ"}}},

    {"หลิน", 1,
     {"ไผ่ร้องเพลงเมื่อเราตัดอย่างรู้ใจ",
      "ป่าไผ่สูงขึ้นทุกปีเลยนะ",
      "ทางล่างแห้งดี เดินทางนั้นเถอะ"},
     {"ข้าจะสอนเจ้าฟังเสียงไผ่ให้ดีขึ้น",
      "ป่าไผ่ต้อนรับเจ้าเหมือนคนในบ้านแล้ว"},
     {{8, 13, 1, 700.0f,  "ตัดไผ่"},
      {13, 16, 1, 1500.0f, "มัดลำไผ่"},
      {16, 20, 1, 2150.0f, "พักที่กระท่อม"}}},

    {"นก", 2,
     {"จดหมายเดินทางไวกว่าเสียงลือ",
      "ข้าส่งข่าวไปมาระหว่างหุบเขา",
      "ข้ามมาตั้งสองสะพาน ยังไม่ได้พักเลย"},
     {"ข้าฝากข่าวดีของหมู่บ้านให้เจ้าได้",
      "เมื่อมีเจ้าอยู่ ผู้คนก็ใกล้กันขึ้น"},
     {{7, 12, 1, 420.0f,  "ออกส่งจดหมาย"},
      {12, 17, 1, 2600.0f, "เดินทางไกล"},
      {17, 20, 1, 1500.0f, "พักข้างกองไผ่"}}},

    {"สม", 3,
     {"สัปดาห์นี้น้ำในแม่น้ำลดลง",
      "ช่วงบ่ายปลากินเหยื่อดีที่สุด",
      "ระวังกระแสน้ำตรงสะพานที่พังด้วย"},
     {"ไว้วันหลังข้าจะพาเจ้าลองทอดแห",
      "แม่น้ำสงบขึ้นเมื่อมีเพื่อนนั่งข้างๆ"},
     {{6, 11, 2, 760.0f, "ตรวจแหจับปลา"},
      {14, 19, 2, 1520.0f, "ทอดแหในแม่น้ำ"},
      {19, 22, 2, 1530.0f, "ทำอาหารเย็น"}}},

    {"คำ", 4,
     {"แกะรู้ว่าหมอกจะลงก่อนพวกเรา",
      "ข้าชอบมองตะวันจากยอดเขา",
      "ขึ้นมาดูแสงเช้าสิ วิวนี้ไม่คิดเงิน"},
     {"แกะจำเสียงฝีเท้าของเจ้าได้แล้ว",
      "ขอบใจที่ช่วยดูแลทางเดินและผู้คน"},
     {{5, 9, 3, 2200.0f, "ชมตะวันขึ้น"},
      {9, 15, 3, 900.0f,  "พาแกะเดินเล่น"},
      {15, 20, 3, 1500.0f, "พาแกะกลับบ้าน"}}},

    {"แม่", 5,
     {"ประตูเก่ายังเปิดรับผู้คนยามเย็น",
      "จุดตะเกียงไว้ต้อนรับ ไม่ใช่เพราะกลัว",
      "กลับมาอีกทีตอนฟ้าเป็นสีชมพูนะ"},
     {"ศาลนี้เป็นบ้านของเจ้าเสมอ",
      "เจ้าช่วยให้แสงสว่างกลับมาที่หุบเขา"},
     {{6, 11, 4, 520.0f,  "กวาดหน้าประตู"},
      {11, 17, 4, 1100.0f, "ดูแลศาล"},
      {17, 21, 4, 1820.0f, "จุดตะเกียง"}}},

    {"บาน", 6,
     {"สะพานต้องใช้ไม้ใหม่อีกสามแผ่น",
      "ไม้จากป่าเหนือแข็งแรงดีนะ",
      "รอให้ไม้แห้งก่อนค่อยใช้"},
     {"ข้าซ่อมสะพานได้ไวขึ้นเมื่อมีเจ้า",
      "ชาวบ้านทุกคนพูดถึงน้ำใจของเจ้า"},
     {{8, 12, 0, 1300.0f, "ซ่อมราวสะพาน"},
      {12, 17, 0, 700.0f,  "เลื่อยแผ่นไม้"},
      {17, 20, 0, 1300.0f, "กวาดขี้เลื่อย"}}},

    {"พิม", 7,
     {"วันนี้ข้าเห็นนกสีฟ้าด้วย!",
      "เจ้ารู้ไหมว่าบ่อน้ำอยู่ตรงไหน",
      "ข้าไม่เหนื่อยสักหน่อย ไม่เหนื่อยเลย"},
     {"ข้าเก็บดอกไม้ดอกสวยไว้ให้เจ้า",
      "พรุ่งนี้เรามาวิ่งเล่นด้วยกันอีกนะ"},
     {{8, 12, 0, 700.0f,  "วิ่งไล่ผีเสื้อ"},
      {12, 16, 0, 1500.0f, "เล่นอยู่ข้างบ่อ"},
      {16, 19, 0, 420.0f,  "วิ่งกลับบ้าน"}}},

    {"ต้น", 8,
     {"เรือรั่ว แต่ข้าก็ยังวิดน้ำอยู่",
      "คนยังต้องข้ามแม่น้ำแม้สะพานจะพัง",
      "ผูกเชือกสองรอบ จำไว้นะ"},
     {"ข้าจะพาเจ้านั่งเรือข้ามไปฝั่งโน้น",
      "แม่น้ำกว้างแค่ไหน เราก็ข้ามไปด้วยกัน"},
     {{7, 12, 2, 900.0f,  "ลากเรือขึ้นฝั่ง"},
      {12, 18, 2, 2400.0f, "พาคนข้ามน้ำ"},
      {18, 21, 2, 900.0f,  "เก็บเชือกให้เรียบร้อย"}}},

    {"ดี", 9,
     {"สมุนไพรเก็บตอนเที่ยงดีที่สุด",
      "เอาสามใบพอ สี่ใบจะขมเกินไป",
      "ป่าไผ่เก็บของดีไว้ให้เราเสมอ"},
     {"ข้าจะแบ่งสูตรยาสมุนไพรให้เจ้า",
      "เจ้ารู้จักป่าดีราวกับเติบโตที่นี่"},
     {{9, 14, 1, 1050.0f, "เก็บสมุนไพร"},
      {14, 18, 1, 2400.0f, "ตากสมุนไพรกลางแดด"},
      {18, 20, 1, 1050.0f, "จัดสมุนไพรใส่ถุง"}}},

    {"ฟ้า", 10,
     {"ขนแกะจากสันเขาทำผ้าอุ่นดี",
      "ข้าย้อมผ้าด้วยดอกไม้ ไม่ใช้สารเคมี",
      "ลมบนนี้บอกเราได้ว่าฝนจะมาเมื่อไร"},
     {"ข้าจะทอสีของดอกไม้ที่เจ้าเก็บมา",
      "ผืนผ้านี้มีเรื่องราวของเราทุกคน"},
     {{7, 12, 3, 600.0f,  "ปั่นขนแกะ"},
      {12, 17, 3, 1700.0f, "ย้อมผ้า"},
      {17, 20, 3, 600.0f,  "พับผ้าเก็บ"}}},

    {"ริว", 11,
     {"เสียงกลองคือหัวใจของหุบเขา",
      "ข้าจะตีกลองเมื่อเงายาวขึ้น",
      "ฟังให้ดีก่อนเอ่ยคำพูดนะ"},
     {"ข้าจะสอนจังหวะกลองให้เจ้าสักวัน",
      "จังหวะนี้เป็นของทุกคนที่เดินทางด้วยกัน"},
     {{9, 13, 4, 900.0f,  "ซ้อมตีกลอง"},
      {16, 20, 4, 1500.0f, "ตีกลองที่ลาน"},
      {20, 22, 4, 900.0f,  "ยกกลองกลับบ้าน"}}},

    {"ซิว", 12,
     {"ใบสนทำให้ทางเดินนุ่มขึ้น",
      "ข้ากวาดป่านี้มาสิบปีแล้ว",
      "ได้กลิ่นไหม ยางสนกับสายฝน"},
     {"ข้าดีใจที่มีคนเห็นความงามของป่านี้",
      "ทางเดินนี้จะนุ่มเสมอเมื่อเราเดินไปด้วยกัน"},
     {{7, 12, 5, 600.0f,  "กวาดทางในป่าสน"},
      {12, 17, 5, 1600.0f, "ขนใบสนกลับบ้าน"},
      {17, 21, 5, 600.0f,  "นั่งพักหน้าบ้าน"}}},

    {"พร", 13,
     {"กลางคืนที่นี่เงียบจนได้ยินเสียงป่า",
      "ลองผิวปากเบาๆ แล้วนกฮูกจะตอบ",
      "เดินทางใบสนสิ นุ่มเท้าดี"},
     {"คืนนี้ข้าจะพาเจ้าไปฟังเสียงนกฮูก",
      "ป่ากลางคืนไม่น่ากลัวเมื่อมีเพื่อน"},
     {{6, 10, 5, 2200.0f, "เดินริมป่า"},
      {18, 23, 5, 1340.0f, "ฟังเสียงนกฮูก"},
      {10, 14, 5, 1340.0f, "ซ่อมรั้ว"}}},

    {"มะลิ", 14,
     {"สระน้ำสะท้อนท้องฟ้าทั้งผืน",
      "น้ำจากเมฆเย็นและหวานชื่นใจ",
      "เติมน้ำใส่ถ้วยก่อนตะวันตกนะ"},
     {"ข้าตักน้ำเผื่อเจ้าไว้แล้ว",
      "สระนี้สงบขึ้นทุกครั้งที่เราได้พบกัน"},
     {{8, 13, 6, 900.0f,  "ตักน้ำใส่ไห"},
      {13, 18, 6, 1700.0f, "ซักผ้าริมสระ"},
      {18, 21, 6, 900.0f,  "หิ้วไหกลับบ้าน"}}},

    {"ชิต", 15,
     {"ข้านับดาวจากริมสระน้ำ",
      "เมื่อคืนมีสี่สิบเอ็ดดวง ข้านับสองรอบ",
      "อยู่จนกว่าพระจันทร์จะลอยสูงนะ"},
     {"คืนนี้ข้าจะสอนเจ้านับดาวบนฟ้า",
      "เจ้าคือเพื่อนคนหนึ่งที่ข้าดีใจที่ได้พบ"},
     {{9, 15, 6, 420.0f,  "อ่านหนังสือริมสระ"},
      {21, 24, 6, 1900.0f, "นับดาวบนฟ้า"},
      {15, 19, 6, 1120.0f, "สอนหนังสือเด็กๆ"}}}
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
     "ประตูสามแห่งแห่งทุ่งหญ้า",
     "ไปแตะประตูเรืองแสงทั้งสามแห่งในทุ่งหญ้า"},

    {M_TALK, 0, 0, 1, 0, 6, 10,
     "พูดคุยกับยาย",
     "ยายอยู่บ้านช่วงเช้า ตั้งแต่ 06 ถึง 10 นาฬิกา"},

    {M_COLLECT, 0, PROP_HERB, 3, -1, 0, 24,
     "เก็บสมุนไพรในทุ่ง 3 ชนิด",
     "เก็บสมุนไพร 3 ชิ้น แล้วนำไปให้ยาย"},

    {M_ARRIVE, 1, 0, 1, -1, 0, 24,
     "เดินทางถึงป่าไผ่",
     "เดินไปสุดทางทุ่งหญ้าเพื่อเข้าสู่ป่าไผ่"},

    {M_TALK, 1, 0, 1, 1, 8, 13,
     "พบหลิน คนตัดไผ่",
     "หลินตัดไผ่ตั้งแต่ 08 ถึง 13 นาฬิกา"},

    {M_COLLECT, 1, PROP_HERB, 4, -1, 0, 24,
     "เก็บสมุนไพรในป่าไผ่ 4 ชิ้น",
     "ดีวางสมุนไพรไว้ตามทางในป่าไผ่ 4 ชิ้น"},

    {M_ARRIVE, 2, 0, 1, -1, 0, 24,
     "เดินทางถึงทางข้ามแม่น้ำ",
     "เดินตามทางผ่านกระท่อมในป่าไผ่"},

    {M_VISIT, 2, 0, 3, -1, 0, 24,
     "ประตูสามแห่งริมแม่น้ำ",
     "ไปแตะประตูทั้งสามแห่งที่อยู่เหนือสายน้ำ"},

    {M_TALK, 2, 0, 1, 3, 14, 19,
     "พบสม ชาวประมง",
     "สมออกหาปลาตั้งแต่ 14 ถึง 19 นาฬิกา ระวังกระแสน้ำ"},

    {M_COLLECT, 2, PROP_LAMP, 3, -1, 0, 24,
     "จุดตะเกียงริมแม่น้ำ 3 ดวง",
     "จุดตะเกียง 3 ดวงบนริมฝั่งทั้งสอง"},

    {M_ARRIVE, 3, 0, 1, -1, 0, 24,
     "ขึ้นไปบนสันเขาหมอก",
     "ทางขึ้นสันเขาเริ่มจากริมฝั่งอีกด้าน"},

    {M_TALK, 3, 0, 1, 4, 5, 9,
     "พบคำ คนเลี้ยงแกะยามเช้า",
     "คำชมตะวันขึ้นบนยอดเขาตั้งแต่ 05 ถึง 09 นาฬิกา"},

    {M_COLLECT, 3, PROP_FLOWER, 4, -1, 0, 24,
     "เก็บดอกไม้บนสันเขา 4 ดอก",
     "เก็บดอกไม้ 4 ดอกให้ฟ้าใช้ย้อมผ้า"},

    {M_ARRIVE, 4, 0, 1, -1, 0, 24,
     "ตามหาศาลตะวันเย็น",
     "ประตูเก่าอยู่เลยยอดสันเขาไป"},

    {M_TALK, 4, 0, 1, 5, 18, 21,
     "พบแม่ ผู้ดูแลศาลยามเย็น",
     "แม่จุดตะเกียงตั้งแต่ 18 ถึง 21 นาฬิกา"},

    {M_COLLECT, 4, PROP_FLOWER, 5, -1, 0, 24,
     "เก็บดอกไม้ที่ศาล 5 ดอก",
     "เก็บดอกไม้ 5 ดอกสำหรับเครื่องบูชายามเย็น"},

    {M_VISIT, 4, 0, 3, -1, 0, 24,
     "ประตูสามแห่งบนลานศาล",
     "ไปแตะประตูทั้งสามแห่งบนลานระเบียง"},

    {M_TALK, 0, 0, 1, 0, 6, 10,
     "กลับไปพบยายยามตะวันขึ้น",
     "กลับไปที่ทุ่งหญ้าเพื่อพบยายในยามเช้า"},

    {M_TALK, 1, 0, 1, 2, 12, 17,
     "พบนก บุรุษส่งจดหมายบนทางไกล",
     "นกเดินส่งจดหมายบนทางไกลในป่าไผ่ เวลา 12 ถึง 17 นาฬิกา"},

    {M_VISIT, 3, 0, 3, -1, 0, 24,
     "กลับไปแตะประตูทั้งสามบนสันเขา",
     "เดินข้ามสันเขาอีกครั้งแล้วแตะประตูทั้งสาม"},

    {M_COLLECT, 0, PROP_FLOWER, 2, -1, 0, 24,
     "เก็บดอกไม้จากทุ่ง 2 ดอก",
     "พิมอยากได้ดอกไม้จากทุ่งหญ้า 2 ดอก"},

    {M_ARRIVE, 5, 0, 1, -1, 0, 24,
     "เดินไปตามทางในป่าสน",
     "ทางปูด้วยใบสนเริ่มอยู่หลังศาล"},

    {M_TALK, 3, 0, 1, 4, 9, 15,
     "พบคำพร้อมฝูงแกะ",
     "คำพาฝูงแกะเดินเล่นตั้งแต่ 09 ถึง 15 นาฬิกา"},

    {M_GATHER, 5, 0, 5, -1, 0, 24,
     "เก็บของฝากจากป่าสน 5 ชิ้น",
     "เก็บสมุนไพร ตะเกียง หรือดอกไม้อะไรก็ได้ 5 ชิ้นในป่าสน"},

    {M_NIGHT, 1, 0, 1, -1, 20, 23,
     "ป่าไผ่หลังตะวันตก",
     "อยู่ในป่าไผ่ช่วง 20 ถึง 23 นาฬิกา แล้วลองฟังเสียงรอบตัว"},

    {M_TALK, 1, 0, 1, 9, 9, 14,
     "พบดีในแปลงสมุนไพร",
     "ดีเก็บสมุนไพรในป่าไผ่ตั้งแต่ 09 ถึง 14 นาฬิกา"},

    {M_COLLECT, 5, PROP_LAMP, 2, -1, 0, 24,
     "จุดตะเกียงในป่าสน 2 ดวง",
     "จุดตะเกียงสองดวงในป่าสนให้ซิว"},

    {M_ARRIVE, 6, 0, 1, -1, 0, 24,
     "ขึ้นไปยังสระเมฆ",
     "ทางขึ้นสระเมฆอยู่เลยป่าสนไป"},

    {M_TALK, 4, 0, 1, 11, 16, 20,
     "พบริวที่ลานระเบียง",
     "ริวตีกลองที่ลานตั้งแต่ 16 ถึง 20 นาฬิกา"},

    {M_NIGHT, 4, 0, 1, -1, 21, 24,
     "ตะเกียง เสียงกลอง และหมู่ดาว",
     "อยู่ที่ศาลหลัง 21 นาฬิกา แล้วมองดูท้องฟ้า"},

    {M_GATHER, 6, 0, 4, -1, 0, 24,
     "เก็บของรอบสระเมฆ 4 ชิ้น",
     "เก็บสิ่งของอะไรก็ได้ 4 ชิ้นรอบสระเมฆ"},

    {M_TALK, 4, 0, 1, 5, 6, 11,
     "กลับไปพูดคุยกับแม่อีกครั้ง",
     "พบแม่ที่ประตูในตอนเช้า ตั้งแต่ 06 ถึง 11 นาฬิกา"}
};

/* =========================================
   STATE
   ========================================= */

static int cur_area = 0;
static int cur_minutes = 6 * 60;
static int cur_day = 1;
static float time_acc = 0.0f;

static int active_mission = 0;
static int mission_done[MISSION_COUNT];
static int visit_mask[MISSION_COUNT];
static int collect_hits[MISSION_COUNT];
static int villager_bond[VILLAGER_COUNT];
static int villager_last_talk_day[VILLAGER_COUNT];

static float last_px = 0.0f;
static float last_py = 0.0f;
static int last_ground = 0;

static char dialog_buf[384];
static int dialog_timer = 0;

static char notice_buf[192];
static int notice_timer = 0;
static char time_text_buf[64];

static int ending = 0;
static int ending_page = 0;
static int seen_ending = 0;
static int save_wanted = 0;
static int pickup_wanted = 0;

static const char *ending_lines[8] = {
    "เจ็ดหุบเขาตื่นขึ้นอีกครั้ง",
    "เจ้าเดินผ่านทุ่งหญ้า ป่าไผ่ และสายน้ำ",
    "ผ่านสันเขา ศาลเจ้า ป่าสน และสระเมฆ",
    "ผู้คนทั้งสิบหกจำชื่อเจ้าได้แล้ว",
    "เส้นทางข้างหน้าและข้างหลังเปิดต้อนรับ",
    "ขอบใจที่ร่วมเดินทางไปด้วยกัน",
    "บันทึกการเดินทางลงเมมโมรีการ์ดแล้ว",
    "กดกากบาทเพื่อออกเดินทางอีกครั้ง"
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

static void increase_villager_bond(int index)
{
    if(index >= 0 && index < VILLAGER_COUNT && villager_bond[index] < 4) {
        villager_bond[index]++;
        save_wanted = 1;
    }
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

    snprintf(notice_buf, sizeof(notice_buf), "ภารกิจสำเร็จ: %s",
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
    memset(villager_bond, 0, sizeof(villager_bond));
    memset(villager_last_talk_day, 0, sizeof(villager_last_talk_day));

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

const char *story_time_text(void)
{
    snprintf(time_text_buf, sizeof(time_text_buf), "วันที่ %d  เวลา %02d:%02d",
             cur_day, hour_now(), cur_minutes % 60);

    return time_text_buf;
}

void story_rest(int frames)
{
    /* L1 skips time quickly so schedule-based tasks do not become long waits. */
    time_acc += (float)frames * 4.5f;

    while(time_acc >= 40.0f) {
        time_acc -= 40.0f;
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

int story_villager_bond(int index)
{
    if(index < 0 || index >= VILLAGER_COUNT)
        return 0;

    return villager_bond[index];
}

int story_villager_bonded_count(void)
{
    int total = 0;

    for(int i=0; i<VILLAGER_COUNT; i++) {
        if(villager_bond[i] > 0)
            total++;
    }

    return total;
}

static int story_unused_prop_slots(void)
{
    int total = 0;

    for(int a=0; a<AREA_COUNT; a++)
        total += PROP_MAX - prop_count[a];

    return total;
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
        return "หุบเขาเป็นของทุกคน";

    return missions[active_mission].title;
}

const char *story_quest_hint(void)
{
    if(story_done_count() >= MISSION_COUNT)
        return "พักผ่อน แล้วชมตะวันขึ้นอีกครั้ง";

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
   DIALOG AND INTERACTION
   ========================================= */

static void say(const char *name, const char *text)
{
    snprintf(dialog_buf, sizeof(dialog_buf), "%s: %s", name, text);
    dialog_timer = 600;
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

        set_notice("เก็บของแล้ว");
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
        const char *line;

        if(villager_bond[i] >= 3)
            line = v->bonded[1];
        else if(villager_bond[i] > 0)
            line = v->bonded[0];
        else
            line = v->greet[(cur_day + i) % 3];

        say(v->name, line);

        if(villager_last_talk_day[i] != cur_day) {
            villager_last_talk_day[i] = cur_day;
            increase_villager_bond(i);
        }

        if(m != NULL && m->type == M_TALK && m->villager == i) {
            if(hour_now() >= m->from && hour_now() < m->to) {
                increase_villager_bond(i);
                say(v->name, "ขอบใจที่มาหาข้า เราไว้ใจกันมากขึ้นแล้ว");
                complete_mission();
            }
            else {
                set_notice("ยังไม่ถึงเวลา พักด้วยปุ่ม L1 แล้วค่อยกลับมา");
            }
        }

        return 1;
    }

    /* 3. A prop this task does not need */
    for(int i=0; i<prop_count[area]; i++) {
        PropPose *p = &props[area][i];

        if(p->taken || fabsf(p->x - last_px) > 34.0f)
            continue;

        set_notice("ของชิ้นนี้ยังไม่จำเป็นกับภารกิจ");
        return 1;
    }

    /* 4. Landmark: info only */
    for(int i=0; i<AREA_VIEWS; i++) {
        if(fabsf(landmark_x[area][i] - last_px) > 40.0f)
            continue;

        if(landmark_done[area][i])
            say("ประตู", "ประตูนี้จำเจ้าได้แล้ว");
        else
            say("ประตู", "แตะประตู แล้วหุบเขาจะจดจำเจ้า");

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

    while(time_acc >= 40.0f) {
        time_acc -= 40.0f;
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

    int villager = 0;
    for(int i=0; i<MISSION_COUNT && villager<VILLAGER_COUNT; i++) {
        if(missions[i].type != M_VISIT)
            data->visit[i] = villager_last_talk_day[villager++];
    }

    /* Unused prop slots retain bonds without changing the save format. */
    villager = 0;
    for(int a=0; a<AREA_COUNT && villager<VILLAGER_COUNT; a++) {
        for(int i=prop_count[a]; i<PROP_MAX && villager<VILLAGER_COUNT; i++)
            data->prop_taken[a][i] = (unsigned char)villager_bond[villager++];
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
        if(missions[i].type == M_VISIT)
            visit_mask[i] = visit_mask[i] & 7;
        else
            visit_mask[i] = 0;

        if(collect_hits[i] < 0 || collect_hits[i] > missions[i].count)
            collect_hits[i] = 0;
    }

    for(int a=0; a<AREA_COUNT; a++) {
        for(int v=0; v<AREA_VIEWS; v++)
            landmark_done[a][v] = landmark_done[a][v] ? 1 : 0;

        for(int i=0; i<prop_count[a] && i<PROP_MAX; i++)
            props[a][i].taken = data->prop_taken[a][i] ? 1 : 0;
    }

    memset(villager_bond, 0, sizeof(villager_bond));
    int talker = 0;
    for(int i=0; i<MISSION_COUNT && talker<VILLAGER_COUNT; i++) {
        if(missions[i].type == M_VISIT)
            continue;

        int last_day = data->visit[i];
        if(last_day < 0 || last_day > cur_day)
            last_day = cur_day - 1;
        villager_last_talk_day[talker++] = last_day;
    }

    if(story_unused_prop_slots() < VILLAGER_COUNT)
        return 0;

    int villager = 0;
    for(int a=0; a<AREA_COUNT && villager<VILLAGER_COUNT; a++) {
        for(int i=prop_count[a]; i<PROP_MAX && villager<VILLAGER_COUNT; i++) {
            int bond = data->prop_taken[a][i];

            if(bond > 4)
                bond = 4;

            villager_bond[villager] = bond;
            villager++;
        }
    }

    last_px = 0.0f;
    last_py = 0.0f;
    last_ground = 1;

    return 1;
}
