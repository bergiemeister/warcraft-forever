#include "war_archive.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t rd32(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int lzss_decode(const unsigned char *src, size_t src_size,
                       size_t out_size, unsigned char *out)
{
    unsigned char ring[0x1000];
    size_t r = 0;
    size_t i = 0;
    size_t o = 0;
    unsigned int flags = 0;

    memset(ring, 0, sizeof(ring));
    while (o < out_size) {
        unsigned int c;
        flags >>= 1;
        if (!(flags & 0x100)) {
            if (i >= src_size) {
                return 0;
            }
            flags = (unsigned int)src[i++] | 0xFF00u;
        }
        if (flags & 1u) {
            if (i >= src_size) {
                return 0;
            }
            c = src[i++];
            ring[r] = (unsigned char)c;
            out[o++] = (unsigned char)c;
            r = (r + 1) & 0xFFF;
        } else {
            unsigned int w;
            unsigned int off;
            unsigned int len;
            unsigned int k;
            if (i + 1 >= src_size) {
                return 0;
            }
            w = (unsigned int)src[i] | ((unsigned int)src[i + 1] << 8);
            i += 2;
            off = w & 0xFFF;
            len = (w >> 12) + 3;
            for (k = 0; k < len && o < out_size; k++) {
                c = ring[off];
                ring[r] = (unsigned char)c;
                out[o++] = (unsigned char)c;
                r = (r + 1) & 0xFFF;
                off = (off + 1) & 0xFFF;
            }
        }
    }
    return 1;
}

unsigned char *war_read_file(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    unsigned char *buf;
    long n;

    if (!f) {
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return NULL;
    }
    n = ftell(f);
    if (n <= 0) {
        fclose(f);
        return NULL;
    }
    rewind(f);
    buf = (unsigned char *)malloc((size_t)n);
    if (!buf || fread(buf, 1, (size_t)n, f) != (size_t)n) {
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *size = (size_t)n;
    return buf;
}

unsigned char *war_load_resource(const unsigned char *war, size_t war_size,
                                 unsigned int id, size_t *out_size)
{
    uint32_t version;
    uint32_t count;
    uint32_t index;
    uint32_t offset;
    uint32_t next;
    uint32_t header;
    uint32_t packed_size;
    size_t src_off;
    size_t src_size;
    unsigned int codec;
    unsigned char *out;

    if (war_size < 8) {
        return NULL;
    }
    version = rd32(war);
    count = rd32(war + 4);
    if (version != 0x18 || id < 2 || (uint64_t)(id - 2) >= count) {
        return NULL;
    }
    if ((uint64_t)count * 4 > war_size - 8) {
        return NULL;
    }
    index = id - 2;
    offset = rd32(war + 8 + (size_t)index * 4);
    if (offset == 0xFFFFFFFFu || (uint64_t)offset + 4 > war_size) {
        return NULL;
    }
    next = (index + 1 < count) ? rd32(war + 8 + ((size_t)index + 1) * 4) : (uint32_t)war_size;
    if (next == 0xFFFFFFFFu || next <= offset) {
        next = (uint32_t)war_size;
    }
    src_off = (size_t)offset + 4;
    if (src_off > next || next > war_size) {
        return NULL;
    }
    src_size = (size_t)next - src_off;
    header = rd32(war + offset);
    packed_size = header & 0x1FFFFFFFu;
    codec = header >> 29;
    if ((uint64_t)src_off + src_size > war_size) {
        return NULL;
    }
    out = (unsigned char *)malloc(packed_size ? packed_size : 1);
    if (!out) {
        return NULL;
    }
    if (codec == 0) {
        if (src_size < packed_size) {
            free(out);
            return NULL;
        }
        memcpy(out, war + src_off, packed_size);
    } else if (codec == 1) {
        if (!lzss_decode(war + src_off, src_size, packed_size, out)) {
            free(out);
            return NULL;
        }
    } else {
        free(out);
        return NULL;
    }
    *out_size = packed_size;
    return out;
}
