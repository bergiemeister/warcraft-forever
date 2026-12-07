#ifndef WAR_RELAY_PROTO_H
#define WAR_RELAY_PROTO_H

#include <stddef.h>
#include <stdint.h>

#define WAR_RELAY_DEFAULT_HOST "87.106.215.160"
#define WAR_RELAY_DEFAULT_PORT 25566u
#define WAR_RELAY_MAGIC0 'W'
#define WAR_RELAY_MAGIC1 'R'
#define WAR_RELAY_MAGIC2 '0'
#define WAR_RELAY_MAGIC3 '1'

#define WAR_RLY_CREATE_REQ  0x01u
#define WAR_RLY_CREATE_OK   0x02u
#define WAR_RLY_LIST_REQ    0x03u
#define WAR_RLY_LIST_RESP   0x04u
#define WAR_RLY_JOIN_REQ    0x05u
#define WAR_RLY_JOIN_OK     0x06u
#define WAR_RLY_ERR         0x07u
#define WAR_RLY_KEEPALIVE   0x08u
#define WAR_RLY_LEAVE       0x09u
#define WAR_RLY_DATA        0x0Au
#define WAR_RLY_PEER_LEFT   0x0Bu

#define WAR_RLY_MODE_COOP     0u
#define WAR_RLY_MODE_SKIRMISH 1u
#define WAR_RLY_MODE_ALL      0xFFu

#define WAR_RLY_ERR_NOT_FOUND   1u
#define WAR_RLY_ERR_FULL        2u
#define WAR_RLY_ERR_SERVER_FULL 3u
#define WAR_RLY_ERR_BAD_REQ     4u
#define WAR_RLY_ERR_EXPIRED     5u

#define WAR_RLY_CODE_LEN        6u
#define WAR_RLY_NAME_CAP        16u
#define WAR_RLY_MAP_CAP         32u
#define WAR_RLY_LIST_MAP_CAP    28u
#define WAR_RLY_LIST_ENTRY_SIZE 56u
#define WAR_RLY_LIST_MAX_ITEMS  12u
#define WAR_RLY_DATA_HDR_SIZE   16u
#define WAR_RLY_MAX_PAYLOAD     1200u

static inline void war_rly_wr16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xffu);
    p[1] = (uint8_t)((v >> 8) & 0xffu);
}

static inline void war_rly_wr32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xffu);
    p[1] = (uint8_t)((v >> 8) & 0xffu);
    p[2] = (uint8_t)((v >> 16) & 0xffu);
    p[3] = (uint8_t)((v >> 24) & 0xffu);
}

static inline uint16_t war_rly_rd16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static inline uint32_t war_rly_rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static inline int war_rly_has_magic(const uint8_t *p, size_t len)
{
    return p && len >= 8u && p[0] == WAR_RELAY_MAGIC0 &&
           p[1] == WAR_RELAY_MAGIC1 && p[2] == WAR_RELAY_MAGIC2 &&
           p[3] == WAR_RELAY_MAGIC3;
}

static inline void war_rly_write_magic(uint8_t *p, uint8_t type)
{
    p[0] = WAR_RELAY_MAGIC0;
    p[1] = WAR_RELAY_MAGIC1;
    p[2] = WAR_RELAY_MAGIC2;
    p[3] = WAR_RELAY_MAGIC3;
    p[4] = type;
    p[5] = 0;
    p[6] = 0;
    p[7] = 0;
}

#endif
