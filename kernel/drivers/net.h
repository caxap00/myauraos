#ifndef NET_H
#define NET_H

#include "types.h"

/* ── Network interface types ────────────────────────────────────────────── */
#define NET_TYPE_NONE     0
#define NET_TYPE_ETHERNET 1
#define NET_TYPE_WIFI     2

/* ── WiFi security ─────────────────────────────────────────────────────── */
#define WIFI_SEC_OPEN  0
#define WIFI_SEC_WEP   1
#define WIFI_SEC_WPA   2
#define WIFI_SEC_WPA2  3

#define WIFI_MAX_NETWORKS  8

typedef struct {
    char     ssid[33];
    int      signal;      /* 0-100 */
    int      security;
    int      connected;
} wifi_network_t;

/* ── Global network state ───────────────────────────────────────────────── */
extern int      g_net_wired_up;       /* 1 if RTL8139 found and link is up  */
extern uint8_t  g_net_mac[6];         /* own MAC address                     */
extern uint32_t g_net_ip;             /* IPv4 address (network byte order)   */
extern uint32_t g_net_gw;             /* gateway (network byte order)        */
extern uint32_t g_net_mask;           /* subnet mask (network byte order)    */
extern int      g_net_dhcp_ok;        /* 1 if DHCP lease obtained            */

extern int            g_net_wifi_present;   /* 1 if WiFi PCI card detected   */
extern int            g_net_wifi_connected; /* 1 if associated to an AP       */
extern int            g_wifi_count;
extern wifi_network_t g_wifi_networks[WIFI_MAX_NETWORKS];

/* ── Public API ─────────────────────────────────────────────────────────── */
void net_init(void);        /* detect NIC, init, run DHCP */
void net_poll(void);        /* call periodically to receive packets */

/* Format helpers (buf must be at least 16 / 18 bytes respectively) */
void net_ip_str (uint32_t ip,          char *buf);
void net_mac_str(const uint8_t *mac,   char *buf);

/* WiFi */
void        wifi_scan(void);
int         wifi_connect(int idx);   /* returns 1 on success */
void        wifi_disconnect(void);
const char *wifi_card_name(void);    /* name of detected WiFi adapter */

#endif /* NET_H */
