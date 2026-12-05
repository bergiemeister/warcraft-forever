#ifndef WAR_ARCHIVE_H
#define WAR_ARCHIVE_H

#include <stddef.h>
#include <stdint.h>

unsigned char *war_read_file(const char *path, size_t *size);
unsigned char *war_load_resource(const unsigned char *war, size_t war_size,
                                 unsigned int id, size_t *out_size);

#endif
