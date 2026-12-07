#include "war_net.h"

#include "war_relay_proto.h"

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>

#include <stdio.h>
#include <string.h>

static int set_peer(WarNet *net, const struct sockaddr_in *addr)
{
    if (!net || !addr || sizeof(*addr) > sizeof(net->peer)) {
        return 0;
    }
    memset(net->peer, 0, sizeof(net->peer));
    memcpy(net->peer, addr, sizeof(*addr));
    net->peer_len = sizeof(*addr);
    return 1;
}

static int resolve_ipv4_internal(const char *host, unsigned int port,
                                 struct sockaddr_in *out)
{
    const char *target = (host && *host) ? host : "127.0.0.1";
    unsigned long ip_val;
    struct addrinfo hints;
    struct addrinfo *res = NULL;
    char port_str[16];

    if (!out) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    ip_val = inet_addr(target);
    if (ip_val != INADDR_NONE || strcmp(target, "255.255.255.255") == 0) {
        out->sin_family = AF_INET;
        out->sin_port = htons((u_short)port);
        out->sin_addr.s_addr = ip_val;
        return 1;
    }
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    snprintf(port_str, sizeof(port_str), "%u", port);
    if (getaddrinfo(target, port_str, &hints, &res) == 0 && res) {
        if (res->ai_addrlen >= sizeof(*out) && res->ai_addr) {
            memcpy(out, res->ai_addr, sizeof(*out));
            freeaddrinfo(res);
            return 1;
        }
        freeaddrinfo(res);
    }
    return 0;
}

int war_net_resolve(const char *host, unsigned int port,
                    unsigned char out_addr[16], int *out_len)
{
    WSADATA wsa;
    struct sockaddr_in addr;
    int ok;

    if (!out_addr || !out_len) {
        return 0;
    }
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        return 0;
    }
    ok = resolve_ipv4_internal(host, port, &addr);
    if (ok) {
        memset(out_addr, 0, 16);
        memcpy(out_addr, &addr, sizeof(addr));
        *out_len = (int)sizeof(addr);
    }
    WSACleanup();
    return ok;
}

int war_net_init(WarNet *net, WarNetMode mode, const char *host,
                 unsigned int port, unsigned int local_port)
{
    WSADATA wsa;
    SOCKET sock;
    struct sockaddr_in addr;
    u_long nonblocking = 1;

    if (!net || mode == WAR_NET_MODE_NONE) {
        return 0;
    }
    memset(net, 0, sizeof(*net));
    net->mode = mode;
    net->port = (uint16_t)port;
    net->local_port = (uint16_t)local_port;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        return 0;
    }
    sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == INVALID_SOCKET) {
        WSACleanup();
        return 0;
    }
    ioctlsocket(sock, FIONBIO, &nonblocking);
    if (mode == WAR_NET_MODE_HOST) {
#ifdef SO_EXCLUSIVEADDRUSE
        BOOL excl = TRUE;
        setsockopt(sock, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char *)&excl,
                   sizeof(excl));
#endif
    } else {
        BOOL reuse = TRUE;
        setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (const char *)&reuse,
                   sizeof(reuse));
    }
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((u_short)local_port);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR) {
        closesocket(sock);
        WSACleanup();
        return 0;
    }
    if (mode == WAR_NET_MODE_CLIENT) {
        if (!resolve_ipv4_internal(host, port, &addr) || !set_peer(net, &addr)) {
            closesocket(sock);
            WSACleanup();
            return 0;
        }
    }
    net->socket = (uintptr_t)sock;
    net->ready = 1;
    return 1;
}

int war_net_init_relay(WarNet *net, WarNetMode mode, const char *server_host,
                       unsigned int server_port, uint32_t room_id,
                       uint32_t token, uint8_t seat, const char *code)
{
    if (!net || mode == WAR_NET_MODE_NONE || !server_host || !*server_host ||
        server_port == 0 || room_id == 0 || token == 0) {
        return 0;
    }
    if (!war_net_init(net, WAR_NET_MODE_CLIENT, server_host, server_port, 0u)) {
        return 0;
    }
    net->mode = mode;
    net->relay_active = 1;
    net->relay_room_id = room_id;
    net->relay_token = token;
    net->relay_seat = seat;
    net->relay_port = (uint16_t)server_port;
    snprintf(net->relay_host, sizeof(net->relay_host), "%s", server_host);
    snprintf(net->relay_code, sizeof(net->relay_code), "%s", code ? code : "");
    {
        uint8_t bind_pkt[16];

        memset(bind_pkt, 0, sizeof(bind_pkt));
        war_rly_write_magic(bind_pkt, WAR_RLY_KEEPALIVE);
        bind_pkt[5] = 0xffu;
        bind_pkt[6] = 0xffu;
        war_rly_wr32(bind_pkt + 8, room_id);
        war_rly_wr32(bind_pkt + 12, token);
        war_net_relay_send_raw(net, bind_pkt, sizeof(bind_pkt));
    }
    return 1;
}

int war_net_relay_send_raw(WarNet *net, const uint8_t *pkt, size_t size)
{
    SOCKET sock;
    int result;

    if (!net || !net->ready || !pkt || size == 0 || size > 1300 ||
        net->peer_len == 0) {
        return 0;
    }
    sock = (SOCKET)net->socket;
    result = sendto(sock, (const char *)pkt, (int)size, 0,
                    (const struct sockaddr *)net->peer, net->peer_len);
    if (result == SOCKET_ERROR) {
        return 0;
    }
    net->sent++;
    return 1;
}

int war_net_relay_send_keepalive(WarNet *net, int is_public, uint8_t mode_flag,
                                 const char *map_label)
{
    uint8_t pkt[48];

    if (!net || !net->ready || !net->relay_active) {
        return 0;
    }
    memset(pkt, 0, sizeof(pkt));
    war_rly_write_magic(pkt, WAR_RLY_KEEPALIVE);
    pkt[5] = is_public ? 1u : 0u;
    pkt[6] = mode_flag;
    war_rly_wr32(pkt + 8, net->relay_room_id);
    war_rly_wr32(pkt + 12, net->relay_token);
    if (map_label && *map_label) {
        snprintf((char *)(pkt + 16), WAR_RLY_MAP_CAP, "%s", map_label);
    }
    return war_net_relay_send_raw(net, pkt, sizeof(pkt));
}

void war_net_relay_send_leave(WarNet *net)
{
    uint8_t pkt[16];
    int k;

    if (!net || !net->ready || !net->relay_active ||
        net->relay_room_id == 0 || net->relay_token == 0) {
        return;
    }
    memset(pkt, 0, sizeof(pkt));
    war_rly_write_magic(pkt, WAR_RLY_LEAVE);
    war_rly_wr32(pkt + 8, net->relay_room_id);
    war_rly_wr32(pkt + 12, net->relay_token);
    for (k = 0; k < 2; k++) {
        war_net_relay_send_raw(net, pkt, sizeof(pkt));
    }
}

void war_net_free(WarNet *net)
{
    if (!net || !net->ready) {
        return;
    }
    if (net->relay_active) {
        war_net_relay_send_leave(net);
    }
    closesocket((SOCKET)net->socket);
    WSACleanup();
    memset(net, 0, sizeof(*net));
}

int war_net_send(WarNet *net, const uint8_t *data, size_t size)
{
    SOCKET sock;
    int result;

    if (!net || !net->ready || !data || size == 0 || size > 1200 ||
        net->peer_len == 0) {
        return 0;
    }
    if (net->relay_active) {
        uint8_t wrapped[WAR_RLY_DATA_HDR_SIZE + WAR_RLY_MAX_PAYLOAD];

        war_rly_write_magic(wrapped, WAR_RLY_DATA);
        wrapped[5] = net->relay_seat;
        war_rly_wr16(wrapped + 6, (uint16_t)size);
        war_rly_wr32(wrapped + 8, net->relay_room_id);
        war_rly_wr32(wrapped + 12, net->relay_token);
        memcpy(wrapped + WAR_RLY_DATA_HDR_SIZE, data, size);
        return war_net_relay_send_raw(net, wrapped,
                                      WAR_RLY_DATA_HDR_SIZE + size);
    }
    sock = (SOCKET)net->socket;
    result = sendto(sock, (const char *)data, (int)size, 0,
                    (const struct sockaddr *)net->peer, net->peer_len);
    if (result == SOCKET_ERROR) {
        return 0;
    }
    net->sent++;
    return 1;
}

static int recv_relay_packet(WarNet *net, uint8_t *data, size_t capacity,
                             size_t *size, char *from_ip, size_t ip_cap,
                             unsigned int *from_port)
{
    SOCKET sock = (SOCKET)net->socket;
    uint8_t buf[WAR_RLY_DATA_HDR_SIZE + WAR_RLY_MAX_PAYLOAD + 64];
    int guard;

    for (guard = 0; guard < 32; guard++) {
        struct sockaddr_in from;
        int from_len = sizeof(from);
        int result = recvfrom(sock, (char *)buf, (int)sizeof(buf), 0,
                              (struct sockaddr *)&from, &from_len);
        uint32_t room_id;

        if (result <= 0) {
            return 0;
        }
        if (!war_rly_has_magic(buf, (size_t)result)) {
            continue;
        }
        if (buf[4] == WAR_RLY_KEEPALIVE) {
            if ((size_t)result >= 12u &&
                war_rly_rd32(buf + 8) == net->relay_room_id) {
                net->relay_last_rx_ms++;
            }
            continue;
        }
        if (buf[4] == WAR_RLY_PEER_LEFT && (size_t)result >= 12u) {
            room_id = war_rly_rd32(buf + 8);
            if (room_id != net->relay_room_id || capacity < 4u) {
                continue;
            }
            data[0] = 0x44u; /* COOP_NET_PKT_BYE */
            data[1] = buf[5];
            data[2] = 0;
            data[3] = 0;
            *size = 4u;
            if (from_ip && ip_cap > 0) {
                snprintf(from_ip, ip_cap, "ONLINE");
            }
            if (from_port) {
                *from_port = net->relay_port;
            }
            net->received++;
            return 1;
        }
        if (buf[4] == WAR_RLY_DATA && (size_t)result >= WAR_RLY_DATA_HDR_SIZE) {
            uint16_t plen = war_rly_rd16(buf + 6);

            room_id = war_rly_rd32(buf + 8);
            if (room_id != net->relay_room_id || plen == 0 ||
                plen > WAR_RLY_MAX_PAYLOAD ||
                (size_t)plen + WAR_RLY_DATA_HDR_SIZE > (size_t)result ||
                (size_t)plen > capacity) {
                continue;
            }
            memcpy(data, buf + WAR_RLY_DATA_HDR_SIZE, plen);
            *size = (size_t)plen;
            if (from_ip && ip_cap > 0) {
                snprintf(from_ip, ip_cap, "ONLINE");
            }
            if (from_port) {
                *from_port = net->relay_port;
            }
            net->received++;
            return 1;
        }
    }
    return 0;
}

int war_net_recv(WarNet *net, uint8_t *data, size_t capacity, size_t *size)
{
    SOCKET sock;
    struct sockaddr_in from;
    int from_len = sizeof(from);
    int result;

    if (!net || !net->ready || !data || !size || capacity == 0) {
        return 0;
    }
    if (net->relay_active) {
        return recv_relay_packet(net, data, capacity, size, NULL, 0, NULL);
    }
    sock = (SOCKET)net->socket;
    result = recvfrom(sock, (char *)data, (int)capacity, 0,
                      (struct sockaddr *)&from, &from_len);
    if (result <= 0) {
        return 0;
    }
    if (net->mode == WAR_NET_MODE_HOST && net->peer_len == 0) {
        set_peer(net, &from);
    }
    *size = (size_t)result;
    net->received++;
    return 1;
}

int war_net_set_peer(WarNet *net, const char *host, unsigned int port)
{
    struct sockaddr_in addr;

    if (!net || !net->ready) {
        return 0;
    }
    if (net->relay_active) {
        return 1;
    }
    if (!resolve_ipv4_internal(host, port, &addr)) {
        return 0;
    }
    net->port = (uint16_t)port;
    return set_peer(net, &addr);
}

int war_net_enable_broadcast(WarNet *net)
{
    BOOL bcast = TRUE;

    if (!net || !net->ready) {
        return 0;
    }
    return setsockopt((SOCKET)net->socket, SOL_SOCKET, SO_BROADCAST,
                      (const char *)&bcast, sizeof(bcast)) != SOCKET_ERROR;
}

int war_net_send_to(WarNet *net, const uint8_t *data, size_t size,
                    const char *host, unsigned int port)
{
    struct sockaddr_in addr;
    int result;

    if (!net || !net->ready || !data || size == 0 || size > 1200 ||
        !host || !*host) {
        return 0;
    }
    if (net->relay_active) {
        return war_net_send(net, data, size);
    }
    if (!resolve_ipv4_internal(host, port, &addr)) {
        return 0;
    }
    result = sendto((SOCKET)net->socket, (const char *)data, (int)size, 0,
                    (const struct sockaddr *)&addr, sizeof(addr));
    if (result == SOCKET_ERROR) {
        return 0;
    }
    net->sent++;
    return 1;
}

int war_net_recv_from(WarNet *net, uint8_t *data, size_t capacity, size_t *size,
                      char *from_ip, size_t ip_cap, unsigned int *from_port)
{
    SOCKET sock;
    struct sockaddr_in from;
    int from_len = sizeof(from);
    int result;

    if (!net || !net->ready || !data || !size || capacity == 0) {
        return 0;
    }
    if (net->relay_active) {
        return recv_relay_packet(net, data, capacity, size, from_ip, ip_cap,
                                 from_port);
    }
    sock = (SOCKET)net->socket;
    result = recvfrom(sock, (char *)data, (int)capacity, 0,
                      (struct sockaddr *)&from, &from_len);
    if (result <= 0) {
        return 0;
    }
    if (from_ip && ip_cap > 0) {
        const char *s = inet_ntoa(from.sin_addr);

        if (s) {
            strncpy(from_ip, s, ip_cap - 1);
            from_ip[ip_cap - 1] = '\0';
        } else {
            from_ip[0] = '\0';
        }
    }
    if (from_port) {
        *from_port = (unsigned int)ntohs(from.sin_port);
    }
    *size = (size_t)result;
    net->received++;
    return 1;
}

int war_net_local_ipv4(char *out, size_t cap)
{
    WSADATA wsa;
    SOCKET sock;
    struct sockaddr_in dst;
    struct sockaddr_in local;
    int local_len = sizeof(local);

    if (!out || cap < 16) {
        return 0;
    }
    strncpy(out, "127.0.0.1", cap - 1);
    out[cap - 1] = '\0';
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        return 0;
    }
    sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock != INVALID_SOCKET) {
        memset(&dst, 0, sizeof(dst));
        dst.sin_family = AF_INET;
        dst.sin_port = htons(53);
        dst.sin_addr.s_addr = inet_addr("8.8.8.8");
        if (connect(sock, (const struct sockaddr *)&dst, sizeof(dst)) == 0 &&
            getsockname(sock, (struct sockaddr *)&local, &local_len) == 0) {
            const char *s = inet_ntoa(local.sin_addr);

            if (s && strcmp(s, "0.0.0.0") != 0) {
                strncpy(out, s, cap - 1);
                out[cap - 1] = '\0';
            }
        }
        closesocket(sock);
    }
    WSACleanup();
    return 1;
}
