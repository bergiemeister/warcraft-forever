#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "war_relay_proto.h"

#include <ctype.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET war_sock_t;
#define WAR_INVALID_SOCK INVALID_SOCKET
#define war_close_sock(s) closesocket(s)
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int war_sock_t;
#define WAR_INVALID_SOCK (-1)
#define war_close_sock(s) close(s)
#endif

#define WAR_SERVER_MAX_ROOMS 128
#define WAR_HOST_TIMEOUT_MS  35000u
#define WAR_GUEST_TIMEOUT_MS 25000u
#define WAR_NONCE_WINDOW_MS  10000u

typedef struct {
    int active;
    uint32_t room_id;
    uint32_t host_token;
    uint32_t guest_token;
    uint32_t host_nonce;
    uint32_t guest_nonce;
    uint8_t mode;
    uint8_t is_public;
    uint8_t has_guest;
    char code[8];
    char host_name[WAR_RLY_NAME_CAP];
    char guest_name[WAR_RLY_NAME_CAP];
    char map_label[WAR_RLY_MAP_CAP];
    struct sockaddr_in host_addr;
    struct sockaddr_in guest_addr;
    uint64_t created_ms;
    uint64_t host_last_ms;
    uint64_t guest_last_ms;
} RelayRoom;

static volatile sig_atomic_t g_running = 1;
static RelayRoom g_rooms[WAR_SERVER_MAX_ROOMS];
static uint32_t g_next_room_id = 1u;
static uint64_t g_rng_state = 0x9e3779b97f4a7c15ULL;
static int g_verbose = 1;

static void on_signal(int sig)
{
    (void)sig;
    g_running = 0;
}

static uint64_t now_ms(void)
{
#ifdef _WIN32
    return (uint64_t)GetTickCount64();
#else
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0) {
        return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)(ts.tv_nsec / 1000000L);
    }
    return (uint64_t)time(NULL) * 1000ULL;
#endif
}

static void rng_seed(void)
{
    uint64_t s = now_ms() ^ ((uint64_t)time(NULL) << 17);
#ifndef _WIN32
    FILE *f = fopen("/dev/urandom", "rb");

    if (f) {
        uint64_t r = 0;
        if (fread(&r, sizeof(r), 1, f) == 1) {
            s ^= r;
        }
        fclose(f);
    }
#else
    LARGE_INTEGER qpc;
    if (QueryPerformanceCounter(&qpc)) {
        s ^= (uint64_t)qpc.QuadPart * 0xbf58476d1ce4e5b9ULL;
    }
#endif
    if (s == 0) {
        s = 0x517cc1b727220a95ULL;
    }
    g_rng_state = s;
}

static uint32_t rng_u32(void)
{
    uint64_t x = g_rng_state;

    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    g_rng_state = x;
    return (uint32_t)((x * 0x2545F4914F6CDD1DULL) >> 32);
}

static void sanitize_str(char *dst, size_t cap, const char *src, size_t src_cap)
{
    size_t i = 0;
    size_t j = 0;

    if (!dst || cap == 0) {
        return;
    }
    if (!src) {
        dst[0] = '\0';
        return;
    }
    while (j < src_cap && src[j] != '\0' && i + 1 < cap) {
        unsigned char c = (unsigned char)src[j++];

        if (c >= 32u && c < 127u) {
            dst[i++] = (char)c;
        } else if (c == '\t' || c == ' ') {
            dst[i++] = ' ';
        }
    }
    dst[i] = '\0';
}

static void normalize_code(char *dst, const char *src, size_t src_cap)
{
    size_t i = 0;
    size_t j = 0;

    while (j < src_cap && src[j] != '\0' && i < WAR_RLY_CODE_LEN) {
        unsigned char c = (unsigned char)src[j++];

        if (isalnum(c)) {
            dst[i++] = (char)toupper(c);
        }
    }
    while (i < 8u) {
        dst[i++] = '\0';
    }
}

static int addr_equal(const struct sockaddr_in *a, const struct sockaddr_in *b)
{
    return a && b && a->sin_family == b->sin_family &&
           a->sin_port == b->sin_port &&
           a->sin_addr.s_addr == b->sin_addr.s_addr;
}

static RelayRoom *find_room_by_id(uint32_t id)
{
    int i;

    if (id == 0) {
        return NULL;
    }
    for (i = 0; i < WAR_SERVER_MAX_ROOMS; i++) {
        if (g_rooms[i].active && g_rooms[i].room_id == id) {
            return &g_rooms[i];
        }
    }
    return NULL;
}

static RelayRoom *find_room_by_code(const char *code)
{
    int i;

    if (!code || !*code) {
        return NULL;
    }
    for (i = 0; i < WAR_SERVER_MAX_ROOMS; i++) {
        if (g_rooms[i].active && strcmp(g_rooms[i].code, code) == 0) {
            return &g_rooms[i];
        }
    }
    return NULL;
}

static void generate_unique_code(char out[8])
{
    static const char alphabet[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    size_t n = sizeof(alphabet) - 1u;
    int attempt;
    char tmp[8];

    for (attempt = 0; attempt < 64; attempt++) {
        int i;

        for (i = 0; i < (int)WAR_RLY_CODE_LEN; i++) {
            tmp[i] = alphabet[rng_u32() % n];
        }
        tmp[WAR_RLY_CODE_LEN] = '\0';
        tmp[7] = '\0';
        if (!find_room_by_code(tmp)) {
            memcpy(out, tmp, 8);
            return;
        }
    }
    snprintf(out, 8, "%06u", (unsigned)(rng_u32() % 1000000u));
}

static void send_pkt(war_sock_t sock, const struct sockaddr_in *dst,
                     const uint8_t *buf, size_t len)
{
    if (!dst || !buf || len == 0) {
        return;
    }
    sendto(sock, (const char *)buf, (int)len, 0,
           (const struct sockaddr *)dst, sizeof(*dst));
}

static void send_err(war_sock_t sock, const struct sockaddr_in *dst,
                     uint8_t err_code, uint32_t nonce, const char *msg)
{
    uint8_t pkt[44];

    memset(pkt, 0, sizeof(pkt));
    war_rly_write_magic(pkt, WAR_RLY_ERR);
    pkt[5] = err_code;
    war_rly_wr32(pkt + 8, nonce);
    if (msg) {
        snprintf((char *)(pkt + 12), 32, "%s", msg);
    }
    send_pkt(sock, dst, pkt, sizeof(pkt));
}

static void send_create_ok(war_sock_t sock, const RelayRoom *r)
{
    uint8_t pkt[28];

    memset(pkt, 0, sizeof(pkt));
    war_rly_write_magic(pkt, WAR_RLY_CREATE_OK);
    pkt[5] = r->mode;
    pkt[6] = r->is_public;
    war_rly_wr32(pkt + 8, r->host_nonce);
    war_rly_wr32(pkt + 12, r->room_id);
    war_rly_wr32(pkt + 16, r->host_token);
    memcpy(pkt + 20, r->code, 8);
    send_pkt(sock, &r->host_addr, pkt, sizeof(pkt));
}

static void send_join_ok(war_sock_t sock, const RelayRoom *r)
{
    uint8_t pkt[44];

    memset(pkt, 0, sizeof(pkt));
    war_rly_write_magic(pkt, WAR_RLY_JOIN_OK);
    pkt[5] = r->mode;
    pkt[6] = 1u;
    war_rly_wr32(pkt + 8, r->guest_nonce);
    war_rly_wr32(pkt + 12, r->room_id);
    war_rly_wr32(pkt + 16, r->guest_token);
    memcpy(pkt + 20, r->code, 8);
    memcpy(pkt + 28, r->host_name, WAR_RLY_NAME_CAP);
    send_pkt(sock, &r->guest_addr, pkt, sizeof(pkt));
}

static void send_peer_left(war_sock_t sock, const struct sockaddr_in *dst,
                           uint8_t left_seat, uint32_t room_id)
{
    uint8_t pkt[12];

    memset(pkt, 0, sizeof(pkt));
    war_rly_write_magic(pkt, WAR_RLY_PEER_LEFT);
    pkt[5] = left_seat;
    war_rly_wr32(pkt + 8, room_id);
    send_pkt(sock, dst, pkt, sizeof(pkt));
}

static void handle_create(war_sock_t sock, const struct sockaddr_in *from,
                          const uint8_t *buf, size_t len, uint64_t t)
{
    uint32_t nonce;
    uint8_t mode;
    uint8_t is_public;
    int i;
    int free_idx = -1;
    RelayRoom *r;

    if (len < 28u) {
        send_err(sock, from, WAR_RLY_ERR_BAD_REQ, 0u, "BAD CREATE PACKET");
        return;
    }
    mode = buf[5] ? WAR_RLY_MODE_SKIRMISH : WAR_RLY_MODE_COOP;
    is_public = buf[6] ? 1u : 0u;
    nonce = war_rly_rd32(buf + 8);

    /* Idempotent retry from same host with same nonce */
    for (i = 0; i < WAR_SERVER_MAX_ROOMS; i++) {
        if (g_rooms[i].active && g_rooms[i].host_nonce == nonce &&
            addr_equal(&g_rooms[i].host_addr, from) &&
            t - g_rooms[i].created_ms < WAR_NONCE_WINDOW_MS) {
            send_create_ok(sock, &g_rooms[i]);
            return;
        }
        if (!g_rooms[i].active && free_idx < 0) {
            free_idx = i;
        }
    }
    if (free_idx < 0) {
        send_err(sock, from, WAR_RLY_ERR_SERVER_FULL, nonce, "SERVER ROOMS FULL");
        return;
    }

    r = &g_rooms[free_idx];
    memset(r, 0, sizeof(*r));
    r->active = 1;
    r->room_id = g_next_room_id++;
    if (g_next_room_id == 0) {
        g_next_room_id = 1u;
    }
    r->host_token = rng_u32();
    if (r->host_token == 0) {
        r->host_token = 0x13572468u;
    }
    r->host_nonce = nonce;
    r->mode = mode;
    r->is_public = is_public;
    r->has_guest = 0;
    generate_unique_code(r->code);
    sanitize_str(r->host_name, sizeof(r->host_name), (const char *)(buf + 12),
                 WAR_RLY_NAME_CAP);
    if (!r->host_name[0]) {
        snprintf(r->host_name, sizeof(r->host_name), "HOST");
    }
    if (len >= 60u) {
        sanitize_str(r->map_label, sizeof(r->map_label), (const char *)(buf + 28),
                     WAR_RLY_MAP_CAP);
    }
    if (!r->map_label[0]) {
        snprintf(r->map_label, sizeof(r->map_label),
                 mode == WAR_RLY_MODE_COOP ? "CO-OP" : "SKIRMISH");
    }
    r->host_addr = *from;
    r->created_ms = t;
    r->host_last_ms = t;
    send_create_ok(sock, r);
    if (g_verbose) {
        char ip[INET_ADDRSTRLEN] = "0.0.0.0";
        inet_ntop(AF_INET, &from->sin_addr, ip, sizeof(ip));
        printf("[room %s] created id=%u mode=%s pub=%u host=%s (%s:%u)\n",
               r->code, (unsigned)r->room_id,
               r->mode == WAR_RLY_MODE_COOP ? "coop" : "skirmish",
               (unsigned)r->is_public, r->host_name, ip,
               (unsigned)ntohs(from->sin_port));
        fflush(stdout);
    }
}

static void handle_list(war_sock_t sock, const struct sockaddr_in *from,
                        const uint8_t *buf, size_t len, uint64_t t)
{
    uint8_t filter;
    uint32_t seq;
    uint8_t pkt[12 + WAR_RLY_LIST_MAX_ITEMS * WAR_RLY_LIST_ENTRY_SIZE];
    uint8_t count = 0;
    uint8_t total_pub = 0;
    int i;

    if (len < 12u) {
        return;
    }
    filter = buf[5];
    seq = war_rly_rd32(buf + 8);
    memset(pkt, 0, sizeof(pkt));
    war_rly_write_magic(pkt, WAR_RLY_LIST_RESP);
    war_rly_wr32(pkt + 8, seq);

    for (i = 0; i < WAR_SERVER_MAX_ROOMS; i++) {
        const RelayRoom *r = &g_rooms[i];
        uint8_t *ent;
        uint64_t age_s;

        if (!r->active || !r->is_public) {
            continue;
        }
        if (filter != WAR_RLY_MODE_ALL && r->mode != filter) {
            continue;
        }
        if (total_pub < 255u) {
            total_pub++;
        }
        if (r->has_guest) {
            continue;
        }
        if (count >= WAR_RLY_LIST_MAX_ITEMS) {
            continue;
        }
        ent = pkt + 12u + (size_t)count * WAR_RLY_LIST_ENTRY_SIZE;
        memcpy(ent, r->code, 8);
        ent[8] = r->mode;
        ent[9] = r->has_guest ? 2u : 1u;
        ent[10] = 2u;
        age_s = (t > r->created_ms) ? ((t - r->created_ms) / 1000ULL) : 0ULL;
        ent[11] = (uint8_t)(age_s > 255ULL ? 255ULL : age_s);
        memcpy(ent + 12, r->host_name, WAR_RLY_NAME_CAP);
        snprintf((char *)(ent + 28), WAR_RLY_LIST_MAP_CAP, "%.*s",
                 (int)(WAR_RLY_LIST_MAP_CAP - 1u), r->map_label);
        count++;
    }
    pkt[5] = count;
    pkt[6] = total_pub;
    send_pkt(sock, from, pkt,
             12u + (size_t)count * WAR_RLY_LIST_ENTRY_SIZE);
}

static void handle_join(war_sock_t sock, const struct sockaddr_in *from,
                        const uint8_t *buf, size_t len, uint64_t t)
{
    uint32_t nonce;
    char code[8];
    RelayRoom *r;

    if (len < 20u) {
        send_err(sock, from, WAR_RLY_ERR_BAD_REQ, 0u, "BAD JOIN PACKET");
        return;
    }
    nonce = war_rly_rd32(buf + 8);
    normalize_code(code, (const char *)(buf + 12), 8);
    r = find_room_by_code(code);
    if (!r) {
        send_err(sock, from, WAR_RLY_ERR_NOT_FOUND, nonce, "ROOM NOT FOUND");
        return;
    }
    if (r->has_guest) {
        /* Idempotent retry from same guest with same nonce */
        if (r->guest_nonce == nonce && addr_equal(&r->guest_addr, from)) {
            send_join_ok(sock, r);
            return;
        }
        send_err(sock, from, WAR_RLY_ERR_FULL, nonce, "ROOM IS FULL");
        return;
    }

    r->has_guest = 1;
    r->guest_nonce = nonce;
    r->guest_token = rng_u32();
    if (r->guest_token == 0 || r->guest_token == r->host_token) {
        r->guest_token = r->host_token ^ 0x5a5aa5a5u;
        if (r->guest_token == 0) {
            r->guest_token = 0x24681357u;
        }
    }
    r->guest_addr = *from;
    r->guest_last_ms = t;
    if (len >= 36u) {
        sanitize_str(r->guest_name, sizeof(r->guest_name),
                     (const char *)(buf + 20), WAR_RLY_NAME_CAP);
    }
    if (!r->guest_name[0]) {
        snprintf(r->guest_name, sizeof(r->guest_name), "P2");
    }
    send_join_ok(sock, r);
    if (g_verbose) {
        char ip[INET_ADDRSTRLEN] = "0.0.0.0";
        inet_ntop(AF_INET, &from->sin_addr, ip, sizeof(ip));
        printf("[room %s] guest joined name=%s (%s:%u)\n",
               r->code, r->guest_name, ip, (unsigned)ntohs(from->sin_port));
        fflush(stdout);
    }
}

static void handle_keepalive(war_sock_t sock, const struct sockaddr_in *from,
                             const uint8_t *buf, size_t len, uint64_t t)
{
    uint32_t room_id;
    uint32_t token;
    RelayRoom *r;
    uint8_t pong[12];

    if (len < 16u) {
        return;
    }
    room_id = war_rly_rd32(buf + 8);
    token = war_rly_rd32(buf + 12);
    r = find_room_by_id(room_id);
    if (!r) {
        return;
    }
    if (token == r->host_token) {
        r->host_addr = *from;
        r->host_last_ms = t;
        if (buf[5] <= 1u) {
            r->is_public = buf[5];
        }
        if (buf[6] <= WAR_RLY_MODE_SKIRMISH) {
            r->mode = buf[6];
        }
        if (len >= 48u && buf[16] != '\0') {
            sanitize_str(r->map_label, sizeof(r->map_label),
                         (const char *)(buf + 16), WAR_RLY_MAP_CAP);
        }
    } else if (r->has_guest && token == r->guest_token) {
        r->guest_addr = *from;
        r->guest_last_ms = t;
    } else {
        return;
    }

    memset(pong, 0, sizeof(pong));
    war_rly_write_magic(pong, WAR_RLY_KEEPALIVE);
    pong[5] = r->has_guest ? 1u : 0u;
    war_rly_wr32(pong + 8, r->room_id);
    send_pkt(sock, from, pong, sizeof(pong));
}

static void handle_leave(war_sock_t sock, const uint8_t *buf, size_t len)
{
    uint32_t room_id;
    uint32_t token;
    RelayRoom *r;

    if (len < 16u) {
        return;
    }
    room_id = war_rly_rd32(buf + 8);
    token = war_rly_rd32(buf + 12);
    r = find_room_by_id(room_id);
    if (!r) {
        return;
    }
    if (token == r->host_token) {
        if (r->has_guest) {
            send_peer_left(sock, &r->guest_addr, 0u, r->room_id);
        }
        if (g_verbose) {
            printf("[room %s] closed by host\n", r->code);
            fflush(stdout);
        }
        memset(r, 0, sizeof(*r));
    } else if (r->has_guest && token == r->guest_token) {
        r->has_guest = 0;
        r->guest_token = 0;
        r->guest_nonce = 0;
        send_peer_left(sock, &r->host_addr, 1u, r->room_id);
        if (g_verbose) {
            printf("[room %s] guest left\n", r->code);
            fflush(stdout);
        }
    }
}

static void handle_data(war_sock_t sock, const struct sockaddr_in *from,
                        uint8_t *buf, size_t len, uint64_t t)
{
    uint32_t room_id;
    uint32_t token;
    uint16_t plen;
    RelayRoom *r;

    if (len < WAR_RLY_DATA_HDR_SIZE) {
        return;
    }
    plen = war_rly_rd16(buf + 6);
    room_id = war_rly_rd32(buf + 8);
    token = war_rly_rd32(buf + 12);
    if (plen == 0 || plen > WAR_RLY_MAX_PAYLOAD ||
        (size_t)plen + WAR_RLY_DATA_HDR_SIZE > len) {
        return;
    }
    r = find_room_by_id(room_id);
    if (!r) {
        return;
    }
    if (token == r->host_token) {
        r->host_addr = *from;
        r->host_last_ms = t;
        if (r->has_guest) {
            buf[5] = 0u;
            war_rly_wr32(buf + 12, 0u);
            send_pkt(sock, &r->guest_addr, buf,
                     WAR_RLY_DATA_HDR_SIZE + (size_t)plen);
        }
    } else if (r->has_guest && token == r->guest_token) {
        r->guest_addr = *from;
        r->guest_last_ms = t;
        buf[5] = 1u;
        war_rly_wr32(buf + 12, 0u);
        send_pkt(sock, &r->host_addr, buf,
                 WAR_RLY_DATA_HDR_SIZE + (size_t)plen);
    }
}

static void cleanup_rooms(war_sock_t sock, uint64_t t)
{
    int i;

    for (i = 0; i < WAR_SERVER_MAX_ROOMS; i++) {
        RelayRoom *r = &g_rooms[i];

        if (!r->active) {
            continue;
        }
        if (t > r->host_last_ms &&
            (t - r->host_last_ms) > WAR_HOST_TIMEOUT_MS) {
            if (r->has_guest) {
                send_peer_left(sock, &r->guest_addr, 0u, r->room_id);
            }
            if (g_verbose) {
                printf("[room %s] expired (host timeout)\n", r->code);
                fflush(stdout);
            }
            memset(r, 0, sizeof(*r));
            continue;
        }
        if (r->has_guest && t > r->guest_last_ms &&
            (t - r->guest_last_ms) > WAR_GUEST_TIMEOUT_MS) {
            r->has_guest = 0;
            r->guest_token = 0;
            r->guest_nonce = 0;
            send_peer_left(sock, &r->host_addr, 1u, r->room_id);
            if (g_verbose) {
                printf("[room %s] guest timed out\n", r->code);
                fflush(stdout);
            }
        }
    }
}

int main(int argc, char **argv)
{
    unsigned int port = WAR_RELAY_DEFAULT_PORT;
    const char *env_port = getenv("WAR_RELAY_PORT");
    war_sock_t sock = WAR_INVALID_SOCK;
    struct sockaddr_in bind_addr;
    int i;
    uint64_t last_cleanup = 0;

    if (env_port && *env_port) {
        unsigned int p = (unsigned int)strtoul(env_port, NULL, 10);
        if (p > 0 && p <= 65535u) {
            port = p;
        }
    }
    for (i = 1; i < argc; i++) {
        if ((strcmp(argv[i], "--port") == 0 || strcmp(argv[i], "-p") == 0) &&
            i + 1 < argc) {
            unsigned int p = (unsigned int)strtoul(argv[++i], NULL, 10);
            if (p > 0 && p <= 65535u) {
                port = p;
            }
        } else if (strcmp(argv[i], "--quiet") == 0 || strcmp(argv[i], "-q") == 0) {
            g_verbose = 0;
        }
    }

    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);
    rng_seed();
    memset(g_rooms, 0, sizeof(g_rooms));

#ifdef _WIN32
    {
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            fprintf(stderr, "WSAStartup failed\n");
            return 1;
        }
    }
#endif

    sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == WAR_INVALID_SOCK) {
        fprintf(stderr, "socket() failed\n");
        return 1;
    }

    memset(&bind_addr, 0, sizeof(bind_addr));
    bind_addr.sin_family = AF_INET;
    bind_addr.sin_port = htons((uint16_t)port);
    bind_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(sock, (const struct sockaddr *)&bind_addr, sizeof(bind_addr)) != 0) {
        fprintf(stderr, "bind() on UDP port %u failed\n", port);
        war_close_sock(sock);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    printf("Warcraft - Forever Relay Server listening on UDP port %u (max rooms %d)\n",
           port, WAR_SERVER_MAX_ROOMS);
    fflush(stdout);

    while (g_running) {
        fd_set rfds;
        struct timeval tv;
        int ready;
        uint64_t t = now_ms();

        FD_ZERO(&rfds);
        FD_SET(sock, &rfds);
        tv.tv_sec = 0;
        tv.tv_usec = 250000;

#ifdef _WIN32
        ready = select(0, &rfds, NULL, NULL, &tv);
#else
        ready = select(sock + 1, &rfds, NULL, NULL, &tv);
#endif
        if (ready > 0 && FD_ISSET(sock, &rfds)) {
            for (;;) {
                uint8_t buf[1500];
                struct sockaddr_in from;
                socklen_t from_len = sizeof(from);
                int n;

                memset(&from, 0, sizeof(from));
#ifdef _WIN32
                {
                    u_long avail = 0;
                    if (ioctlsocket(sock, FIONREAD, &avail) != 0 || avail == 0) {
                        break;
                    }
                    n = recvfrom(sock, (char *)buf, (int)sizeof(buf), 0,
                                 (struct sockaddr *)&from, &from_len);
                }
#else
                n = recvfrom(sock, buf, sizeof(buf), MSG_DONTWAIT,
                             (struct sockaddr *)&from, &from_len);
#endif
                if (n <= 0) {
                    break;
                }
                t = now_ms();
                if (!war_rly_has_magic(buf, (size_t)n)) {
                    continue;
                }
                switch (buf[4]) {
                case WAR_RLY_CREATE_REQ:
                    handle_create(sock, &from, buf, (size_t)n, t);
                    break;
                case WAR_RLY_LIST_REQ:
                    handle_list(sock, &from, buf, (size_t)n, t);
                    break;
                case WAR_RLY_JOIN_REQ:
                    handle_join(sock, &from, buf, (size_t)n, t);
                    break;
                case WAR_RLY_KEEPALIVE:
                    handle_keepalive(sock, &from, buf, (size_t)n, t);
                    break;
                case WAR_RLY_LEAVE:
                    handle_leave(sock, buf, (size_t)n);
                    break;
                case WAR_RLY_DATA:
                    handle_data(sock, &from, buf, (size_t)n, t);
                    break;
                default:
                    break;
                }
            }
        }
        t = now_ms();
        if (t - last_cleanup >= 1000ULL) {
            last_cleanup = t;
            cleanup_rooms(sock, t);
        }
    }

    printf("Warcraft - Forever Relay Server shutting down\n");
    fflush(stdout);
    war_close_sock(sock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
