#include "war_net.h"

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>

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
        const char *target = (host && *host) ? host : "127.0.0.1";
        unsigned long ip_val = inet_addr(target);

        if (ip_val == INADDR_NONE && strcmp(target, "255.255.255.255") != 0) {
            closesocket(sock);
            WSACleanup();
            return 0;
        }
        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_port = htons((u_short)port);
        addr.sin_addr.s_addr = ip_val;
        if (!set_peer(net, &addr)) {
            closesocket(sock);
            WSACleanup();
            return 0;
        }
    }
    net->socket = (uintptr_t)sock;
    net->ready = 1;
    return 1;
}

void war_net_free(WarNet *net)
{
    if (!net || !net->ready) {
        return;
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
    sock = (SOCKET)net->socket;
    result = sendto(sock, (const char *)data, (int)size, 0,
                    (const struct sockaddr *)net->peer, net->peer_len);
    if (result == SOCKET_ERROR) {
        return 0;
    }
    net->sent++;
    return 1;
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
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((u_short)port);
    addr.sin_addr.s_addr = inet_addr(host && *host ? host : "127.0.0.1");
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
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((u_short)port);
    addr.sin_addr.s_addr = inet_addr(host);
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
