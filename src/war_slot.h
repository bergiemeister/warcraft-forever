#ifndef WAR_SLOT_H
#define WAR_SLOT_H

#include <stddef.h>
#include <stdint.h>

typedef struct WarSession WarSession;

#define WAR_SLOT_COUNT 7
#define WAR_SLOT_IMAGE_SIZE 0x1c20eu
#define WAR_SLOT_IMAGE_SIZE_LEGACY 0x109eeu

int war_slot_path(char *out, size_t cap, const char *dir, int slot);
int war_slot_write(const WarSession *session, const char *path, const char *name);
int war_slot_load(WarSession *session, const unsigned char *war, size_t war_size,
                  const char *path);
int war_slot_probe(const char *path, char *name, size_t cap);
int war_slot_probe_meta(const char *path, char *name, size_t cap,
                        uint32_t *out_scenario_id, uint32_t *out_tick);
int war_slot_export_blob(const char *path, const unsigned char *war,
                         size_t war_size, unsigned char *out_buf, size_t cap,
                         size_t *out_size);

#endif
