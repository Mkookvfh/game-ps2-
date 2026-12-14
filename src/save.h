/* =========================================
   MUEANG ISARA - SAVE DATA
   Progress is written to a PlayStation 2
   memory card as one small data file.
   The same struct is used by story.c to
   take a snapshot and to restore it.
   ========================================= */

#ifndef SAVE_H
#define SAVE_H

#include "story.h"

#define SAVE_MAGIC   0x3141534Du   /* "MSA1" */
#define SAVE_VERSION 2u

#define SAVE_SLOT_FOLDER "BESLES-00001MUEANG"
#define SAVE_FILE_NAME   "save.dat"

typedef struct {
    unsigned int magic;
    unsigned int version;
    unsigned int bytes;

    /* Story state */
    int area;
    int minutes;
    int day;
    int active_mission;
    int seen_ending;

    int done[MISSION_COUNT];
    int visit[MISSION_COUNT];
    int collect[MISSION_COUNT];
    int landmark[AREA_COUNT][AREA_VIEWS];
    unsigned char prop_taken[AREA_COUNT][PROP_MAX];

    /* Walk state */
    float player_x;
    int player_facing;
    unsigned int play_frames;
    unsigned int walks;      /* how many walks were started */

    unsigned int check;      /* checksum of every field above */
} SaveData;

unsigned int save_checksum(const SaveData *data);

/* Memory card setup. Returns 1 when a card answers. */
int save_init(void);

/* Returns 1 when a readable save file is on the card. */
int save_present(void);

/* Returns 1 when the whole struct was written. */
int save_write(const SaveData *data);

/* Returns 1 when a valid save was read into data. */
int save_read(SaveData *data);

/* ---- Story side (implemented in story.c) ---- */
void story_save_to(SaveData *data);
int story_load_from(const SaveData *data);

#endif
