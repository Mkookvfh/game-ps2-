/* =========================================
   MUEANG ISARA - MEMORY CARD SAVE
   Writes BESLES-00001MUEANG/save.dat and a
   matching icon.sys on the card in slot 1
   of memory card port 0 (mc0:).

   Build with -DSAVE_HOST_TEST to use a plain
   file instead, so the format can be tested
   on a PC.
   ========================================= */

#include "save.h"
#include <string.h>
#include <stdio.h>

/* =========================================
   CHECKSUM (FNV-1a over every byte but check)
   ========================================= */

unsigned int save_checksum(const SaveData *data)
{
    const unsigned char *p = (const unsigned char *)data;
    unsigned int sum = 2166136261u;
    int size = (int)sizeof(SaveData) - (int)sizeof(unsigned int);

    for(int i=0; i<size; i++) {
        sum ^= (unsigned int)p[i];
        sum *= 16777619u;
    }

    return sum;
}

/* =========================================
   HOST BUILD: ONE PLAIN FILE
   ========================================= */

#ifdef SAVE_HOST_TEST

static void host_file_name(int slot, char *buf, int size)
{
    if(slot == 0)
        snprintf(buf, size, "save.dat");
    else
        snprintf(buf, size, "save%d.dat", slot);
}

static int host_no_card = 0;
static int host_full = 0;

void save_test_no_card(int on)
{
    host_no_card = on;
}

void save_test_card_full(int on)
{
    host_full = on;
}

int save_init(void)
{
    return host_no_card ? 0 : 1;
}

/* 1 = one good file, 0 = no file, 2 = file there but unusable */
static int host_decode_slot(int slot, SaveData *data)
{
    SaveData tmp;
    FILE *f;
    int got;
    char path[64];

    if(host_no_card)
        return SAVE_STATE_NONE;

    host_file_name(slot, path, sizeof(path));

    f = fopen(path, "rb");

    if(f == NULL)
        return SAVE_STATE_NONE;

    got = (fread(&tmp, sizeof(tmp), 1, f) == 1);

    fclose(f);

    if(!got)
        return SAVE_STATE_BROKEN;

    if(tmp.magic != SAVE_MAGIC || tmp.version != SAVE_VERSION ||
       tmp.bytes != (unsigned int)sizeof(SaveData))
        return SAVE_STATE_BROKEN;

    if(save_checksum(&tmp) != tmp.check)
        return SAVE_STATE_BROKEN;

    if(data != NULL)
        *data = tmp;

    return SAVE_STATE_OK;
}

int save_state_slot(int slot)
{
    return host_decode_slot(slot, NULL);
}

int save_present_slot(int slot)
{
    return host_decode_slot(slot, NULL) == SAVE_STATE_OK;
}

int save_read_slot(int slot, SaveData *data)
{
    return host_decode_slot(slot, data) == SAVE_STATE_OK;
}

int save_write_slot(int slot, const SaveData *data)
{
    SaveData tmp = *data;
    FILE *f;
    char path[64];

    if(host_no_card)
        return 0;

    tmp.magic = SAVE_MAGIC;
    tmp.version = SAVE_VERSION;
    tmp.bytes = (unsigned int)sizeof(SaveData);
    tmp.check = save_checksum(&tmp);

    host_file_name(slot, path, sizeof(path));

    /* A full card: only part of the file lands, like a real card. */
    if(host_full) {
        f = fopen(path, "wb");

        if(f != NULL) {
            fwrite(&tmp, 16, 1, f);
            fclose(f);
        }

        return 0;
    }

    f = fopen(path, "wb");

    if(f == NULL)
        return 0;

    int ok = (fwrite(&tmp, sizeof(tmp), 1, f) == 1);

    fclose(f);

    if(!ok)
        return 0;

    /* Read back, so a half write never counts as a save. */
    return host_decode_slot(slot, NULL) == SAVE_STATE_OK;
}

/* Slot 0 keeps the old single-file behaviour. */
int save_state(void) { return save_state_slot(0); }
int save_present(void) { return save_present_slot(0); }
int save_read(SaveData *data) { return save_read_slot(0, data); }
int save_write(const SaveData *data) { return save_write_slot(0, data); }

/* =========================================
   PS2 BUILD: MEMORY CARD THROUGH libmc
   ========================================= */

#else

#include <libmc.h>
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <fcntl.h>

#define ICON_PATH SAVE_SLOT_FOLDER "/icon.sys"

static void mc_save_path(int slot, char *buf, int size)
{
    if(slot == 0)
        snprintf(buf, size, SAVE_SLOT_FOLDER "/" SAVE_FILE_NAME);
    else
        snprintf(buf, size, SAVE_SLOT_FOLDER "/save%d.dat", slot);
}

static int mc_state = -1;   /* -1 unknown, 0 no card, 1 ready */

static void load_mc_modules(void)
{
    SifLoadModule("rom0:XSIO2MAN", 0, NULL);
    SifLoadModule("rom0:XMCMAN", 0, NULL);
    SifLoadModule("rom0:XMCSERV", 0, NULL);
}

int save_init(void)
{
    if(mc_state >= 0)
        return mc_state;

    load_mc_modules();

    if(mcInit(MC_TYPE_XMC) < 0) {
        if(mcInit(MC_TYPE_MC) < 0) {
            mc_state = 0;
            return 0;
        }
    }

    /* A card may or may not be in the slot. The first real file call
       below reports that better than a card info query. */
    mc_state = 1;

    return mc_state;
}

/* The save needs its own folder. An existing folder is fine. */
static void ensure_folder(void)
{
    mcMkDir(0, 0, SAVE_SLOT_FOLDER);
}

static int icon_exists(void)
{
    int fd = mcOpen(0, 0, ICON_PATH, O_RDONLY);

    if(fd < 0)
        return 0;

    mcClose(fd);

    return 1;
}

static int write_icon(void)
{
    mcIcon icon;
    int fd;
    static const char *title = "Mueang Isara\nValley Walk";
    unsigned char *raw = (unsigned char *)icon.title;
    int i;

    memset(&icon, 0, sizeof(icon));
    memcpy(icon.head, "PS2D", 4);

    icon.type = MCICON_TYPE_SAVED_DATA;
    icon.nlOffset = 16;
    icon.trans = 0x60;

    for(i=0; title[i] != '\0' && i<67; i++)
        raw[i] = (unsigned char)title[i];

    /* Gentle green light, like the meadow at dawn. */
    icon.bgCol[0][0] = 40;  icon.bgCol[0][1] = 72;  icon.bgCol[0][2] = 52;
    icon.bgCol[1][0] = 210; icon.bgCol[1][1] = 228; icon.bgCol[1][2] = 196;
    icon.bgCol[2][0] = 210; icon.bgCol[2][1] = 228; icon.bgCol[2][2] = 196;
    icon.bgCol[3][0] = 40;  icon.bgCol[3][1] = 72;  icon.bgCol[3][2] = 52;

    icon.lightDir[0][0] = 0.5f; icon.lightDir[0][1] = 0.5f; icon.lightDir[0][2] = 0.5f;
    icon.lightDir[1][0] = 0.0f; icon.lightDir[1][1] = -0.4f; icon.lightDir[1][2] = -0.1f;
    icon.lightDir[2][0] = -0.5f; icon.lightDir[2][1] = -0.5f; icon.lightDir[2][2] = 0.5f;

    icon.lightCol[0][0] = 0.3f; icon.lightCol[0][1] = 0.3f; icon.lightCol[0][2] = 0.3f;
    icon.lightCol[1][0] = 0.4f; icon.lightCol[1][1] = 0.4f; icon.lightCol[1][2] = 0.4f;
    icon.lightCol[2][0] = 0.5f; icon.lightCol[2][1] = 0.5f; icon.lightCol[2][2] = 0.5f;

    icon.lightAmbient[0] = 0.5f;
    icon.lightAmbient[1] = 0.5f;
    icon.lightAmbient[2] = 0.5f;

    /* No 3D icon file: the browser draws its own. */
    icon.view[0] = '\0';
    icon.copy[0] = '\0';
    icon.del[0] = '\0';

    fd = mcOpen(0, 0, ICON_PATH, O_WRONLY | O_CREAT);

    if(fd < 0)
        return 0;

    int wrote = mcWrite(fd, &icon, sizeof(icon));

    mcClose(fd);

    return wrote == (int)sizeof(icon);
}

/* 1 = one good file, 0 = no file, 2 = file there but unusable */
static int mc_decode_slot(int slot, SaveData *data)
{
    int fd;
    SaveData tmp;
    char path[128];

    if(!save_init())
        return SAVE_STATE_NONE;

    mc_save_path(slot, path, sizeof(path));

    fd = mcOpen(0, 0, path, O_RDONLY);

    if(fd < 0)
        return SAVE_STATE_NONE;

    int got = mcRead(fd, &tmp, sizeof(tmp));

    mcClose(fd);

    if(got != (int)sizeof(tmp))
        return SAVE_STATE_BROKEN;

    if(tmp.magic != SAVE_MAGIC || tmp.version != SAVE_VERSION ||
       tmp.bytes != (unsigned int)sizeof(SaveData))
        return SAVE_STATE_BROKEN;

    if(save_checksum(&tmp) != tmp.check)
        return SAVE_STATE_BROKEN;

    if(data != NULL)
        *data = tmp;

    return SAVE_STATE_OK;
}

int save_state_slot(int slot)
{
    return mc_decode_slot(slot, NULL);
}

int save_present_slot(int slot)
{
    return mc_decode_slot(slot, NULL) == SAVE_STATE_OK;
}

int save_write_slot(int slot, const SaveData *data)
{
    SaveData tmp = *data;
    int fd;
    char path[128];

    if(!save_init())
        return 0;

    ensure_folder();

    tmp.magic = SAVE_MAGIC;
    tmp.version = SAVE_VERSION;
    tmp.bytes = (unsigned int)sizeof(SaveData);
    tmp.check = save_checksum(&tmp);

    mc_save_path(slot, path, sizeof(path));

    fd = mcOpen(0, 0, path, O_WRONLY | O_CREAT);

    if(fd < 0) {
        mc_state = -1;   /* try the card again next time */
        return 0;
    }

    mcSeek(fd, 0, SEEK_SET);

    int wrote = mcWrite(fd, &tmp, sizeof(tmp));

    mcClose(fd);

    if(wrote != (int)sizeof(tmp)) {
        mc_state = -1;
        return 0;
    }

    /* The browser icon is written once, not on every save. */
    if(!icon_exists())
        write_icon();

    /* Read it back: a full or failing card must not look saved. */
    if(mc_decode_slot(slot, NULL) != SAVE_STATE_OK) {
        mc_state = -1;
        return 0;
    }

    return 1;
}

int save_read_slot(int slot, SaveData *data)
{
    return mc_decode_slot(slot, data) == SAVE_STATE_OK;
}

int save_state(void) { return save_state_slot(0); }
int save_present(void) { return save_present_slot(0); }
int save_write(const SaveData *data) { return save_write_slot(0, data); }
int save_read(SaveData *data) { return save_read_slot(0, data); }

#endif
