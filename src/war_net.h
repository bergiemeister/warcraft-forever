#ifndef WAR_NET_H
#define WAR_NET_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
    WAR_NET_MODE_NONE = 0,
    WAR_NET_MODE_HOST,
    WAR_NET_MODE_CLIENT
} WarNetMode;

typedef struct {
    uintptr_t socket;
    unsigned char peer[16];
    int peer_len;
    uint16_t port;
    uint16_t local_port;
    WarNetMode mode;
    int ready;
    int sent;
    int received;
} WarNet;

int war_net_init(WarNet *net, WarNetMode mode, const char *host,
                 unsigned int port, unsigned int local_port);
void war_net_free(WarNet *net);
int war_net_set_peer(WarNet *net, const char *host, unsigned int port);
int war_net_enable_broadcast(WarNet *net);
int war_net_send(WarNet *net, const uint8_t *data, size_t size);
int war_net_send_to(WarNet *net, const uint8_t *data, size_t size,
                    const char *host, unsigned int port);
int war_net_recv(WarNet *net, uint8_t *data, size_t capacity, size_t *size);
int war_net_recv_from(WarNet *net, uint8_t *data, size_t capacity, size_t *size,
                      char *from_ip, size_t ip_cap, unsigned int *from_port);
int war_net_local_ipv4(char *out, size_t cap);

#endif
