#include "war_slot.h"

#include "war_audio.h"
#include "war_fog.h"
#include "war_map.h"
#include "war_save.h"
#include "war_session.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#endif

#define SLOT_FILE_SIZE (0x2cu + WAR_SLOT_IMAGE_SIZE)
#define SLOT_FILE_SIZE_LEGACY (0x2cu + WAR_SLOT_IMAGE_SIZE_LEGACY)
#define SLOT_WRAPPER_OFF 0x56au
#define SLOT_SCENARIO_OFF 0x57eu
#define SLOT_STATE_OFF 0x1136u
#define SLOT_TILE_OFF 0x1336u
#define SLOT_FLAGS_OFF 0x3336u
#define SLOT_OBJECT_MAP_OFF 0x5336u
#define SLOT_FOG_OFF 0x9336u
#define SLOT_UNITS_OFF 0xb336u
#define SLOT_OBJECTS_OFF 0x1b336u
#define SLOT_OBJECTS_OFF_LEGACY 0xfb16u

static const unsigned char slot_magic[8] = {
    'W', 'N', 'A', 'T', 'S', 'L', 'O', 'T'
};

static uint32_t rd32(const unsigned char *p)
{
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static uint16_t rd16(const unsigned char *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static void put16(unsigned char *p, uint32_t value)
{
    p[0] = (unsigned char)(value & 0xffu);
    p[1] = (unsigned char)((value >> 8) & 0xffu);
}

static void put32(unsigned char *p, uint32_t value)
{
    p[0] = (unsigned char)(value & 0xffu);
    p[1] = (unsigned char)((value >> 8) & 0xffu);
    p[2] = (unsigned char)((value >> 16) & 0xffu);
    p[3] = (unsigned char)((value >> 24) & 0xffu);
}

static uint32_t slot_checksum(const unsigned char *image, size_t size)
{
    uint32_t sum = 0;
    size_t i;

    for (i = 0; i + 4 <= size; i += 4) {
        sum = 2u * (sum + rd32(image + i));
    }
    return sum;
}

static int read_slot_file(const char *path, unsigned char *buf,
                          size_t *out_image_size)
{
    FILE *fp;
    long size;
    size_t read_sz;

    if (!path || !buf) {
        return 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return 0;
    }
    size = ftell(fp);
    if (fseek(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return 0;
    }
    if (size >= (long)SLOT_FILE_SIZE) {
        read_sz = SLOT_FILE_SIZE;
        if (out_image_size) {
            *out_image_size = WAR_SLOT_IMAGE_SIZE;
        }
    } else if (size >= (long)SLOT_FILE_SIZE_LEGACY) {
        read_sz = SLOT_FILE_SIZE_LEGACY;
        if (out_image_size) {
            *out_image_size = WAR_SLOT_IMAGE_SIZE_LEGACY;
        }
    } else {
        fclose(fp);
        return 0;
    }
    if (fread(buf, 1, read_sz, fp) != read_sz) {
        fclose(fp);
        return 0;
    }
    fclose(fp);
    return 1;
}

int war_slot_path(char *out, size_t cap, const char *dir, int slot)
{
    size_t n;
    char sep;

    if (!out || !dir || slot < 0 || slot >= WAR_SLOT_COUNT) {
        return 0;
    }
    n = strlen(dir);
    sep = (n > 0 && (dir[n - 1] == '\\' || dir[n - 1] == '/')) ? '\0' : '\\';
    if (sep) {
        snprintf(out, cap, "%s%cnative-slot-%d.sav", dir, sep, slot);
    } else {
        snprintf(out, cap, "%snative-slot-%d.sav", dir, slot);
    }
    return 1;
}

static void ensure_parent_dir(const char *path)
{
#ifdef _WIN32
    char buf[1024];
    size_t i;

    if (!path) {
        return;
    }
    snprintf(buf, sizeof(buf), "%s", path);
    for (i = 0; buf[i]; i++) {
        if (buf[i] == '\\' || buf[i] == '/') {
            char saved = buf[i];

            if (i == 0 || (i == 2 && buf[1] == ':')) {
                continue;
            }
            buf[i] = '\0';
            _mkdir(buf);
            buf[i] = saved;
        }
    }
#else
    (void)path;
#endif
}

int war_slot_write(const WarSession *session, const char *path, const char *name)
{
    unsigned char *file;
    unsigned char *image;
    size_t payload;
    FILE *fp;
    int i;

    if (!session || !path) {
        return 0;
    }
    file = (unsigned char *)calloc(1, SLOT_FILE_SIZE);
    if (!file) {
        return 0;
    }
    image = file + 0x2c;
    if (name) {
        strncpy((char *)file, name, 31);
    }
    file[0x28] = 'W';
    file[0x29] = 'a';
    file[0x2a] = 'r';
    file[0x2b] = '1';
    put16(image, 0x43);
    put16(image + 2, session->net_play_flag ? 1 : 0);
    put32(image + 4, session->id);
    put32(image + 8, session->tick);

    memcpy(image + SLOT_WRAPPER_OFF, slot_magic, sizeof(slot_magic));
    put32(image + SLOT_WRAPPER_OFF + 8, 1);
    put32(image + SLOT_WRAPPER_OFF + 16, (uint32_t)session->own_campaign);
    put16(image + SLOT_WRAPPER_OFF + 18, (uint16_t)session->screen_mode);

    payload = war_save_serialize(session, image + SLOT_UNITS_OFF,
                                 (size_t)(SLOT_OBJECTS_OFF - SLOT_UNITS_OFF));
    if (!payload) {
        fprintf(stderr, "war_slot_write: serialize overflow units=%d cap=%u\n",
                session->sim.count,
                (unsigned)(SLOT_OBJECTS_OFF - SLOT_UNITS_OFF));
        free(file);
        return 0;
    }
    put32(image + SLOT_WRAPPER_OFF + 12, (uint32_t)payload);

    if (session->size > 0) {
        size_t scenario_size = session->size > 0xbb8 ? 0xbb8 : session->size;

        memcpy(image + SLOT_SCENARIO_OFF, session->data, scenario_size);
    }
    put32(image + SLOT_STATE_OFF, session->sim.rng_state);
    put16(image + SLOT_STATE_OFF + 6, (uint16_t)session->id);
    for (i = 0; i < 4; i++) {
        put16(image + SLOT_STATE_OFF + 0x100 + i * 2, session->score.player[i]);
    }
    put16(image + SLOT_STATE_OFF + 0x108, session->score.pool);
    put16(image + SLOT_STATE_OFF + 0x10a, session->score.cap);
    put16(image + SLOT_STATE_OFF + 0x10c, session->score.rate);
    memcpy(image + SLOT_TILE_OFF, session->terrain.tiles, WAR_MAP_TILES * 2);
    memcpy(image + SLOT_FLAGS_OFF, session->terrain.flags, WAR_MAP_TILES * 2);
    memcpy(image + SLOT_FOG_OFF, session->fog.map, WAR_MAP_TILES * 2);
    put32(file + 0x20, slot_checksum(image, WAR_SLOT_IMAGE_SIZE));
    (void)SLOT_OBJECT_MAP_OFF;

    ensure_parent_dir(path);
    fp = fopen(path, "wb");
    if (!fp) {
        free(file);
        return 0;
    }
    if (fwrite(file, 1, SLOT_FILE_SIZE, fp) != SLOT_FILE_SIZE) {
        fclose(fp);
        remove(path);
        free(file);
        return 0;
    }
    fclose(fp);
    free(file);
    return 1;
}

int war_slot_load(WarSession *session, const unsigned char *war, size_t war_size,
                  const char *path)
{
    unsigned char *file;
    unsigned char *image;
    size_t img_size = WAR_SLOT_IMAGE_SIZE;
    size_t max_payload;
    uint32_t payload;
    int ok;

    if (!session || !war || !path) {
        return 0;
    }
    file = (unsigned char *)malloc(SLOT_FILE_SIZE);
    if (!file) {
        return 0;
    }
    if (!read_slot_file(path, file, &img_size) ||
        memcmp(file + 0x28, "War1", 4) != 0) {
        free(file);
        return 0;
    }
    image = file + 0x2c;
    max_payload = (img_size == WAR_SLOT_IMAGE_SIZE_LEGACY)
                      ? (size_t)(SLOT_OBJECTS_OFF_LEGACY - SLOT_UNITS_OFF)
                      : (size_t)(SLOT_OBJECTS_OFF - SLOT_UNITS_OFF);
    if (rd32(file + 0x20) != slot_checksum(image, img_size) ||
        rd16(image) != 0x43 ||
        memcmp(image + SLOT_WRAPPER_OFF, slot_magic, sizeof(slot_magic)) != 0 ||
        rd32(image + SLOT_WRAPPER_OFF + 8) != 1) {
        free(file);
        return 0;
    }
    payload = rd32(image + SLOT_WRAPPER_OFF + 12);
    if (payload > (uint32_t)max_payload) {
        free(file);
        return 0;
    }
    ok = war_save_deserialize(session, war, war_size,
                              image + SLOT_UNITS_OFF, payload);
    if (ok) {
        session->own_campaign = rd32(image + SLOT_WRAPPER_OFF + 16);
        session->screen_mode = rd16(image + SLOT_WRAPPER_OFF + 18);
        if (session->terrain_ready) {
            memcpy(session->terrain.tiles, image + SLOT_TILE_OFF,
                   WAR_MAP_TILES * 2);
            memcpy(session->terrain.flags, image + SLOT_FLAGS_OFF,
                   WAR_MAP_TILES * 2);
        }
        memcpy(session->fog.map, image + SLOT_FOG_OFF, WAR_MAP_TILES * 2);
        war_fog_rebuild(&session->fog, &session->sim, session->fog_owner,
                        session->sim.lan_mode
                            ? 1
                            : (session->sim.coop_mode ? 0
                                                      : session->net_play_flag));
    }
    free(file);
    return ok;
}

int war_slot_export_blob(const char *path, const unsigned char *war,
                         size_t war_size, unsigned char *out_buf, size_t cap,
                         size_t *out_size)
{
    WarSession *tmp;
    size_t len;

    if (!path || !war || !out_buf || cap == 0 || !out_size) {
        return 0;
    }
    tmp = (WarSession *)calloc(1, sizeof(*tmp));
    if (!tmp) {
        return 0;
    }
    war_audio_set_music_suppressed(1);
    if (!war_slot_load(tmp, war, war_size, path)) {
        war_audio_set_music_suppressed(0);
        free(tmp);
        return 0;
    }
    war_audio_set_music_suppressed(0);
    len = war_save_serialize(tmp, out_buf, cap);
    war_session_shutdown(tmp);
    free(tmp);
    if (!len) {
        return 0;
    }
    *out_size = len;
    return 1;
}

int war_slot_probe_meta(const char *path, char *name, size_t cap,
                        uint32_t *out_scenario_id, uint32_t *out_tick)
{
    unsigned char *file;
    unsigned char *image;
    size_t img_size = WAR_SLOT_IMAGE_SIZE;
    int ok = 0;

    if (out_scenario_id) {
        *out_scenario_id = 0;
    }
    if (out_tick) {
        *out_tick = 0;
    }
    if (!path || !name || cap == 0) {
        return 0;
    }
    file = (unsigned char *)malloc(SLOT_FILE_SIZE);
    if (!file) {
        return 0;
    }
    if (read_slot_file(path, file, &img_size) &&
        memcmp(file + 0x28, "War1", 4) == 0) {
        image = file + 0x2c;
        if (rd16(image) == 0x43 &&
            memcmp(image + SLOT_WRAPPER_OFF, slot_magic, sizeof(slot_magic)) == 0 &&
            rd32(file + 0x20) == slot_checksum(image, img_size)) {
            memset(name, 0, cap);
            strncpy(name, (const char *)file, cap - 1);
            if (out_scenario_id) {
                *out_scenario_id = rd32(image + 4);
            }
            if (out_tick) {
                *out_tick = rd32(image + 8);
            }
            ok = 1;
        }
    }
    free(file);
    return ok;
}

int war_slot_probe(const char *path, char *name, size_t cap)
{
    return war_slot_probe_meta(path, name, cap, NULL, NULL);
}
