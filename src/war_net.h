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
    int relay_active;
    uint32_t relay_room_id;
    uint32_t relay_token;
    uint8_t relay_seat;
    uint16_t relay_port;
    char relay_code[8];
    char relay_host[64];
    uint32_t relay_last_rx_ms;
} WarNet;

int war_net_resolve(const char *host, unsigned int port,
                    unsigned char out_addr[16], int *out_len);
int war_net_init(WarNet *net, WarNetMode mode, const char *host,
                 unsigned int port, unsigned int local_port);
int war_net_init_relay(WarNet *net, WarNetMode mode, const char *server_host,
                       unsigned int server_port, uint32_t room_id,
                       uint32_t token, uint8_t seat, const char *code);
int war_net_relay_send_raw(WarNet *net, const uint8_t *pkt, size_t size);
int war_net_relay_send_keepalive(WarNet *net, int is_public, uint8_t mode_flag,
                                 const char *map_label);
void war_net_relay_send_leave(WarNet *net);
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
