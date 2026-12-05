#ifndef WAR_SAVE_H
#define WAR_SAVE_H

#include <stddef.h>
#include <stdint.h>

typedef struct WarSession WarSession;

size_t war_save_serialize(const WarSession *session, unsigned char *buf,
                          size_t cap);
int war_save_deserialize(WarSession *session, const unsigned char *war,
                         size_t war_size, const unsigned char *buf, size_t size);
int war_save_write(const WarSession *session, const char *path);
int war_save_load(WarSession *session, const unsigned char *war, size_t war_size,
                  const char *path);
uint32_t war_save_file_checksum(const char *path);

#endif
