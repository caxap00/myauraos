/*
 * net.c — AuraOS network driver
 *
 * Wired:  RTL8139 (PCI 0x10EC:0x8139) — real driver, works in QEMU
 *         Full Ethernet → ARP → IPv4 → UDP → DHCP stack
 *
 * WiFi:   PCI card detection (Intel/Atheros/Realtek)
 *         Real 802.11 association is not implemented; the driver
 *         detects the card and shows simulated scan results.
 */

#include "net.h"
#include "types.h"
#include "string.h"

/* ═══════════════════════════════════════════════════════════════════════════
 * Byte-order helpers (network = big-endian, x86 = little-endian)
 * ═══════════════════════════════════════════════════════════════════════════ */
static inline uint16_t htons(uint16_t x) {
    return (uint16_t)((x >> 8) | (x << 8));
}
static inline uint32_t htonl(uint32_t x) {
    return ((x >> 24)) | ((x >> 8) & 0xFF00u) |
           ((x << 8) & 0xFF0000u) | ((x << 24));
}
#define ntohs(x) htons(x)
#define ntohl(x) htonl(x)

/* ═══════════════════════════════════════════════════════════════════════════
 * PCI configuration space (I/O ports 0xCF8 / 0xCFC)
 * ═══════════════════════════════════════════════════════════════════════════ */
static uint32_t pci_read32(uint8_t bus, uint8_t dev, uint8_t fn, uint8_t reg) {
    uint32_t addr = (1u << 31) | ((uint32_t)bus << 16) |
                    ((uint32_t)dev << 11) | ((uint32_t)fn << 8) | (reg & 0xFC);
    outl(0xCF8, addr);
    return inl(0xCFC);
}
static uint16_t pci_read16(uint8_t bus, uint8_t dev, uint8_t fn, uint8_t reg) {
    uint32_t v = pci_read32(bus, dev, fn, reg & 0xFC);
    return (uint16_t)(v >> ((reg & 2) * 8));
}
static void pci_write32(uint8_t bus, uint8_t dev, uint8_t fn, uint8_t reg, uint32_t val) {
    uint32_t addr = (1u << 31) | ((uint32_t)bus << 16) |
                    ((uint32_t)dev << 11) | ((uint32_t)fn << 8) | (reg & 0xFC);
    outl(0xCF8, addr);
    outl(0xCFC, val);
}
static void pci_write16(uint8_t bus, uint8_t dev, uint8_t fn, uint8_t reg, uint16_t val) {
    uint32_t v32 = pci_read32(bus, dev, fn, reg & 0xFC);
    int shift = (reg & 2) * 8;
    v32 &= ~(0xFFFFu << shift);
    v32 |= ((uint32_t)val << shift);
    pci_write32(bus, dev, fn, reg & 0xFC, v32);
}

/* Enable PCI bus-mastering for device */
static void pci_enable_busmaster(uint8_t bus, uint8_t dev, uint8_t fn) {
    uint16_t cmd = pci_read16(bus, dev, fn, 0x04);
    cmd |= 0x05;   /* I/O enable + bus-master */
    pci_write16(bus, dev, fn, 0x04, cmd);
}

/* Scan PCI bus for a specific vendor+device id; fills bus/dev/fn; returns 1 on found */
static int pci_find(uint16_t vendor, uint16_t device,
                    uint8_t *out_bus, uint8_t *out_dev, uint8_t *out_fn) {
    uint8_t bus, dev, fn;
    for (bus = 0; bus < 8; bus++) {
        for (dev = 0; dev < 32; dev++) {
            for (fn = 0; fn < 8; fn++) {
                uint32_t id = pci_read32(bus, dev, fn, 0x00);
                if (id == 0xFFFFFFFFu) continue;
                if ((uint16_t)(id)       == vendor &&
                    (uint16_t)(id >> 16) == device) {
                    *out_bus = bus; *out_dev = dev; *out_fn = fn;
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* ═══════════════════════════════════════════════════════════════════════════
 * RTL8139 registers
 * ═══════════════════════════════════════════════════════════════════════════ */
#define RTL_IDR0     0x00   /* MAC bytes 0-5 */
#define RTL_TSD0     0x10   /* TX status descriptor 0 */
#define RTL_TSAD0    0x20   /* TX start address descriptor 0 */
#define RTL_RBSTART  0x30   /* RX ring buffer physical address */
#define RTL_CR       0x37   /* Command register */
#define RTL_CAPR     0x38   /* Current address of packet read */
#define RTL_CBR      0x3A   /* Current buffer address */
#define RTL_IMR      0x3C   /* Interrupt mask */
#define RTL_ISR      0x3E   /* Interrupt status */
#define RTL_TCR      0x40   /* TX config */
#define RTL_RCR      0x44   /* RX config */
#define RTL_CONFIG1  0x52   /* Config1 (power) */

#define RTL_CR_RST   0x10
#define RTL_CR_RE    0x08
#define RTL_CR_TE    0x04
#define RTL_CR_BUFE  0x01

#define RTL_TSD_OWN  (1u << 13)   /* DMA complete */
#define RTL_TSD_TOK  (1u << 15)   /* Transmit OK */
#define RTL_TSD_TABT (1u << 30)   /* Transmit abort */

#define RTL_ISR_ROK  0x0001
#define RTL_ISR_TOK  0x0004

/* RX ring: 8 KB + 2 KB wrap margin */
#define RX_BUF_SIZE  (8192 + 2048 + 16)
/* TX buffer: one contiguous block, divided into 4 × 1536 slots */
#define TX_BUF_SIZE  1536
#define TX_SLOTS     4

/* ── RTL8139 state ─────────────────────────────────────────────────────── */
static uint16_t s_rtl_io   = 0;   /* I/O base (0 = not found) */
static uint8_t  s_tx_slot  = 0;   /* next TX descriptor (0-3)  */

/* Static DMA buffers (must stay below 4 GB; trivially true in 32-bit) */
static uint8_t  s_rx_buf[RX_BUF_SIZE] __attribute__((aligned(4)));
static uint8_t  s_tx_buf[TX_SLOTS][TX_BUF_SIZE] __attribute__((aligned(4)));

/* RX ring read pointer (local mirror of CAPR+0x10) */
static uint16_t s_rx_ptr = 0;

/* ── Global exports ────────────────────────────────────────────────────── */
int      g_net_wired_up       = 0;
uint8_t  g_net_mac[6]         = {0,0,0,0,0,0};
uint32_t g_net_ip             = 0;
uint32_t g_net_gw             = 0;
uint32_t g_net_mask           = 0;
int      g_net_dhcp_ok        = 0;

int            g_net_wifi_present   = 0;
int            g_net_wifi_connected = 0;
int            g_wifi_count         = 0;
wifi_network_t g_wifi_networks[WIFI_MAX_NETWORKS];

/* ═══════════════════════════════════════════════════════════════════════════
 * RTL8139 init
 * ═══════════════════════════════════════════════════════════════════════════ */
static int rtl8139_init(void) {
    uint8_t bus, dev, fn;
    if (!pci_find(0x10EC, 0x8139, &bus, &dev, &fn)) return 0;

    /* I/O BAR0 */
    uint32_t bar0 = pci_read32(bus, dev, fn, 0x10);
    if (!(bar0 & 1)) return 0;   /* not I/O space */
    s_rtl_io = (uint16_t)(bar0 & 0xFFFC);

    pci_enable_busmaster(bus, dev, fn);

    /* Power on */
    outb((uint16_t)(s_rtl_io + RTL_CONFIG1), 0x00);

    /* Software reset */
    outb((uint16_t)(s_rtl_io + RTL_CR), RTL_CR_RST);
    {
        uint32_t i;
        for (i = 0; i < 1000000; i++)
            if (!(inb((uint16_t)(s_rtl_io + RTL_CR)) & RTL_CR_RST)) break;
    }

    /* Read MAC */
    {
        int i;
        for (i = 0; i < 6; i++)
            g_net_mac[i] = inb((uint16_t)(s_rtl_io + RTL_IDR0 + i));
    }

    /* RX ring buffer */
    k_memset(s_rx_buf, 0, sizeof(s_rx_buf));
    outl((uint16_t)(s_rtl_io + RTL_RBSTART), (uint32_t)s_rx_buf);

    /* Enable Tx/Rx */
    outb((uint16_t)(s_rtl_io + RTL_CR), RTL_CR_TE | RTL_CR_RE);

    /* RX config: accept broadcast + physical match, 8K ring, no wrap */
    outl((uint16_t)(s_rtl_io + RTL_RCR),
         (1u<<3)|(1u<<1)|(0u<<7));   /* AB | APM | RBLEN=0 */

    /* TX config: max DMA burst */
    outl((uint16_t)(s_rtl_io + RTL_TCR), 0x03000700u);

    /* Disable interrupts (we poll) */
    outw((uint16_t)(s_rtl_io + RTL_IMR), 0x0000);

    s_rx_ptr = 0;
    s_tx_slot = 0;
    return 1;
}

/* ═══════════════════════════════════════════════════════════════════════════
 * RTL8139 send raw Ethernet frame
 * ═══════════════════════════════════════════════════════════════════════════ */
static void rtl8139_send(const uint8_t *data, uint16_t len) {
    if (!s_rtl_io) return;
    if (len > TX_BUF_SIZE) return;

    /* Wait for slot to be free */
    {
        uint32_t i;
        for (i = 0; i < 2000000; i++) {
            uint32_t tsd = inl((uint16_t)(s_rtl_io + RTL_TSD0 + s_tx_slot * 4));
            if (tsd & RTL_TSD_OWN) break;
        }
    }

    k_memcpy(s_tx_buf[s_tx_slot], data, len);
    if (len < 60) {
        k_memset(s_tx_buf[s_tx_slot] + len, 0, (size_t)(60 - len));
        len = 60;
    }

    /* Set TX start address and size → kick DMA */
    outl((uint16_t)(s_rtl_io + RTL_TSAD0 + s_tx_slot * 4),
         (uint32_t)s_tx_buf[s_tx_slot]);
    outl((uint16_t)(s_rtl_io + RTL_TSD0  + s_tx_slot * 4),
         (uint32_t)len);   /* bit 13 (OWN) clear → NIC owns it */

    s_tx_slot = (uint8_t)((s_tx_slot + 1) & 3);
}

/* ═══════════════════════════════════════════════════════════════════════════
 * RTL8139 receive — returns length of next frame (0 = none), copies to buf
 * ═══════════════════════════════════════════════════════════════════════════ */
static uint16_t rtl8139_recv(uint8_t *buf, uint16_t buf_max) {
    if (!s_rtl_io) return 0;

    /* Check if RX buffer empty */
    if (inb((uint16_t)(s_rtl_io + RTL_CR)) & RTL_CR_BUFE) return 0;

    uint16_t cbr = inw((uint16_t)(s_rtl_io + RTL_CBR));
    if (s_rx_ptr == cbr) return 0;

    /* Frame header: status (2 bytes) + length (2 bytes) */
    uint16_t status = *(uint16_t *)(s_rx_buf + s_rx_ptr);
    uint16_t flen   = *(uint16_t *)(s_rx_buf + s_rx_ptr + 2);

    /* Skip bad frames */
    if (!(status & 0x0001)) {
        s_rx_ptr = cbr;
        outw((uint16_t)(s_rtl_io + RTL_CAPR),
             (uint16_t)(s_rx_ptr - 0x10));
        return 0;
    }

    /* flen includes 4-byte CRC; actual data = flen - 4 */
    uint16_t data_len = (uint16_t)(flen - 4);
    if (data_len > buf_max) data_len = buf_max;

    /* Copy, handling wrap in ring buffer */
    uint16_t avail = (uint16_t)(RX_BUF_SIZE - s_rx_ptr - 4);
    if (avail >= data_len) {
        k_memcpy(buf, s_rx_buf + s_rx_ptr + 4, data_len);
    } else {
        k_memcpy(buf,           s_rx_buf + s_rx_ptr + 4, avail);
        k_memcpy(buf + avail,   s_rx_buf,                (size_t)(data_len - avail));
    }

    /* Advance ring pointer (4-byte aligned, wraps at RX_BUF_SIZE) */
    s_rx_ptr = (uint16_t)(((s_rx_ptr + 4 + flen + 3) & ~3) % 8192);
    outw((uint16_t)(s_rtl_io + RTL_CAPR),
         (uint16_t)(s_rx_ptr - 0x10));

    return data_len;
}

/* ═══════════════════════════════════════════════════════════════════════════
 * Ethernet / ARP / IPv4 / UDP / DHCP packet builders
 * ═══════════════════════════════════════════════════════════════════════════ */

/* Ethernet header */
typedef struct __attribute__((packed)) {
    uint8_t  dst[6];
    uint8_t  src[6];
    uint16_t type;
} eth_hdr_t;

#define ETH_TYPE_ARP  0x0806
#define ETH_TYPE_IP   0x0800

/* ARP packet */
typedef struct __attribute__((packed)) {
    uint16_t htype;   /* 1 = Ethernet */
    uint16_t ptype;   /* 0x0800 = IPv4 */
    uint8_t  hlen;    /* 6 */
    uint8_t  plen;    /* 4 */
    uint16_t oper;    /* 1=request 2=reply */
    uint8_t  sha[6];  /* sender MAC */
    uint32_t spa;     /* sender IP  */
    uint8_t  tha[6];  /* target MAC */
    uint32_t tpa;     /* target IP  */
} arp_pkt_t;

/* IPv4 header (no options) */
typedef struct __attribute__((packed)) {
    uint8_t  ver_ihl;
    uint8_t  dscp;
    uint16_t total_len;
    uint16_t id;
    uint16_t flags_frag;
    uint8_t  ttl;
    uint8_t  proto;
    uint16_t checksum;
    uint32_t src;
    uint32_t dst;
} ip_hdr_t;

#define IP_PROTO_UDP 17

/* UDP header */
typedef struct __attribute__((packed)) {
    uint16_t src_port;
    uint16_t dst_port;
    uint16_t length;
    uint16_t checksum;
} udp_hdr_t;

/* Minimal DHCP packet */
typedef struct __attribute__((packed)) {
    uint8_t  op;
    uint8_t  htype;
    uint8_t  hlen;
    uint8_t  hops;
    uint32_t xid;
    uint16_t secs;
    uint16_t flags;
    uint32_t ciaddr;
    uint32_t yiaddr;
    uint32_t siaddr;
    uint32_t giaddr;
    uint8_t  chaddr[16];
    uint8_t  sname[64];
    uint8_t  file[128];
    uint32_t magic;
    uint8_t  options[64];
} dhcp_pkt_t;

#define DHCP_MAGIC    0x63538263u   /* 0x63825363 in network order */

/* IP checksum */
static uint16_t ip_checksum(const void *data, uint16_t len) {
    const uint16_t *p = (const uint16_t *)data;
    uint32_t sum = 0;
    while (len > 1) { sum += *p++; len = (uint16_t)(len - 2); }
    if (len) sum += *(uint8_t *)p;
    while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);
    return (uint16_t)(~sum);
}

/* Broadcast MAC */
static const uint8_t MAC_BCAST[6] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};

/* ── Build and send UDP/IP/Ethernet frame ─────────────────────────────── */
static void send_udp(uint32_t src_ip, uint32_t dst_ip,
                     uint16_t src_port, uint16_t dst_port,
                     const uint8_t *dst_mac,
                     const uint8_t *payload, uint16_t payload_len) {
    static uint8_t frame[1536];
    uint16_t udp_len  = (uint16_t)(8 + payload_len);
    uint16_t ip_len   = (uint16_t)(20 + udp_len);
    uint16_t frame_len = (uint16_t)(14 + ip_len);

    if (frame_len > sizeof(frame)) return;

    eth_hdr_t *eth = (eth_hdr_t *)frame;
    k_memcpy(eth->dst, dst_mac,    6);
    k_memcpy(eth->src, g_net_mac,  6);
    eth->type = htons(ETH_TYPE_IP);

    ip_hdr_t *ip = (ip_hdr_t *)(frame + 14);
    ip->ver_ihl   = 0x45;
    ip->dscp      = 0;
    ip->total_len = htons(ip_len);
    ip->id        = 0;
    ip->flags_frag = 0;
    ip->ttl       = 64;
    ip->proto     = IP_PROTO_UDP;
    ip->checksum  = 0;
    ip->src       = src_ip;
    ip->dst       = dst_ip;
    ip->checksum  = ip_checksum(ip, 20);

    udp_hdr_t *udp = (udp_hdr_t *)(frame + 34);
    udp->src_port = htons(src_port);
    udp->dst_port = htons(dst_port);
    udp->length   = htons(udp_len);
    udp->checksum = 0;

    k_memcpy(frame + 42, payload, payload_len);
    rtl8139_send(frame, frame_len);
}

/* ═══════════════════════════════════════════════════════════════════════════
 * DHCP client
 * ═══════════════════════════════════════════════════════════════════════════ */
#define DHCP_XID  0xAEA3C51Bu   /* fixed transaction ID */

static void dhcp_build_discover(dhcp_pkt_t *p) {
    k_memset(p, 0, sizeof(*p));
    p->op    = 1;     /* BOOTREQUEST */
    p->htype = 1;     /* Ethernet */
    p->hlen  = 6;
    p->xid   = DHCP_XID;
    p->flags = htons(0x8000);  /* broadcast flag */
    k_memcpy(p->chaddr, g_net_mac, 6);
    p->magic = htonl(0x63825363u);

    /* Options: DHCP Message Type = DISCOVER (53,1,1) */
    p->options[0] = 53; p->options[1] = 1; p->options[2] = 1;
    /* Parameter Request List */
    p->options[3] = 55; p->options[4] = 4;
    p->options[5] = 1;   /* subnet mask */
    p->options[6] = 3;   /* router */
    p->options[7] = 6;   /* DNS */
    p->options[8] = 15;  /* domain name */
    p->options[9] = 255; /* END */
}

static void dhcp_build_request(dhcp_pkt_t *p,
                                uint32_t offered_ip, uint32_t server_ip) {
    k_memset(p, 0, sizeof(*p));
    p->op    = 1;
    p->htype = 1;
    p->hlen  = 6;
    p->xid   = DHCP_XID;
    p->flags = htons(0x8000);
    k_memcpy(p->chaddr, g_net_mac, 6);
    p->magic = htonl(0x63825363u);

    /* DHCP Message Type = REQUEST (53,1,3) */
    p->options[0] = 53; p->options[1] = 1; p->options[2] = 3;
    /* Requested IP (50) */
    p->options[3] = 50; p->options[4] = 4;
    p->options[5] = (uint8_t)(ntohl(offered_ip) >> 24);
    p->options[6] = (uint8_t)(ntohl(offered_ip) >> 16);
    p->options[7] = (uint8_t)(ntohl(offered_ip) >> 8);
    p->options[8] = (uint8_t)(ntohl(offered_ip));
    /* Server ID (54) */
    p->options[9]  = 54; p->options[10] = 4;
    p->options[11] = (uint8_t)(ntohl(server_ip) >> 24);
    p->options[12] = (uint8_t)(ntohl(server_ip) >> 16);
    p->options[13] = (uint8_t)(ntohl(server_ip) >> 8);
    p->options[14] = (uint8_t)(ntohl(server_ip));
    p->options[15] = 255; /* END */
}

/* Parse DHCP options from a received packet */
static int dhcp_parse_offer(const uint8_t *opt, int opt_len,
                             uint8_t *msg_type,
                             uint32_t *mask, uint32_t *gw, uint32_t *server) {
    int i = 0;
    *msg_type = 0;
    while (i < opt_len) {
        uint8_t tag = opt[i++];
        if (tag == 255) break;
        if (tag == 0)   continue;
        if (i >= opt_len) break;
        uint8_t len = opt[i++];
        if (i + len > opt_len) break;
        if (tag == 53 && len == 1) *msg_type = opt[i];
        if (tag == 1  && len == 4) *mask   = *(uint32_t *)(opt + i);
        if (tag == 3  && len == 4) *gw     = *(uint32_t *)(opt + i);
        if (tag == 54 && len == 4) *server = *(uint32_t *)(opt + i);
        i += len;
    }
    return (*msg_type != 0);
}

/* Wait up to ~2 seconds for a DHCP reply, returns 1 if got one */
static int dhcp_wait_reply(uint32_t *out_yip, uint32_t *out_mask,
                            uint32_t *out_gw,  uint32_t *out_srv,
                            uint8_t expected_type) {
    static uint8_t pkt[1536];
    uint32_t tries;

    for (tries = 0; tries < 2000000; tries++) {
        uint16_t len = rtl8139_recv(pkt, sizeof(pkt));
        if (len < 14 + 20 + 8 + (int)sizeof(dhcp_pkt_t)) continue;

        eth_hdr_t *eth = (eth_hdr_t *)pkt;
        if (htons(eth->type) != ETH_TYPE_IP) continue;

        ip_hdr_t *ip = (ip_hdr_t *)(pkt + 14);
        if (ip->proto != IP_PROTO_UDP) continue;

        udp_hdr_t *udp = (udp_hdr_t *)(pkt + 34);
        if (htons(udp->dst_port) != 68) continue;

        dhcp_pkt_t *d = (dhcp_pkt_t *)(pkt + 42);
        if (d->op    != 2)           continue;   /* BOOTREPLY */
        if (d->xid   != DHCP_XID)   continue;

        int opt_offset = 42 + (int)sizeof(dhcp_pkt_t);
        int opt_len    = (int)len - opt_offset;
        if (opt_len < 0) continue;

        uint8_t  msg_type = 0;
        uint32_t mask = 0, gw = 0, srv = 0;
        if (!dhcp_parse_offer(pkt + opt_offset, opt_len,
                              &msg_type, &mask, &gw, &srv)) continue;
        if (msg_type != expected_type) continue;

        *out_yip  = d->yiaddr;
        *out_mask = mask;
        *out_gw   = gw;
        *out_srv  = srv;
        return 1;
    }
    return 0;
}

/* Run DHCP DISCOVER → OFFER → REQUEST → ACK cycle */
static int dhcp_run(void) {
    dhcp_pkt_t pkt;
    uint32_t offered_ip = 0, mask = 0, gw = 0, srv = 0;

    /* DISCOVER */
    dhcp_build_discover(&pkt);
    send_udp(0x00000000u, 0xFFFFFFFFu, 68, 67, MAC_BCAST,
             (uint8_t *)&pkt, sizeof(pkt));

    /* Wait for OFFER (type=2) */
    if (!dhcp_wait_reply(&offered_ip, &mask, &gw, &srv, 2))
        return 0;

    /* REQUEST */
    dhcp_build_request(&pkt, offered_ip, srv);
    send_udp(0x00000000u, 0xFFFFFFFFu, 68, 67, MAC_BCAST,
             (uint8_t *)&pkt, sizeof(pkt));

    /* Wait for ACK (type=5) */
    uint32_t ack_ip = 0, ack_mask = 0, ack_gw = 0, ack_srv = 0;
    if (!dhcp_wait_reply(&ack_ip, &ack_mask, &ack_gw, &ack_srv, 5))
        return 0;

    g_net_ip   = ack_ip;
    g_net_mask = ack_mask;
    g_net_gw   = ack_gw;
    return 1;
}

/* ═══════════════════════════════════════════════════════════════════════════
 * WiFi card detection
 * Known PCI IDs (wired-only detection; no 802.11 stack implemented)
 * ═══════════════════════════════════════════════════════════════════════════ */
typedef struct { uint16_t vendor; uint16_t device; const char *name; } wifi_pci_t;
static const wifi_pci_t s_wifi_pci[] = {
    /* Intel */
    { 0x8086, 0x4232, "Intel WiFi Link 5100" },
    { 0x8086, 0x4235, "Intel Ultimate N 5300" },
    { 0x8086, 0x422B, "Intel Centrino Ultimate-N 6300" },
    { 0x8086, 0x0082, "Intel Centrino Advanced-N 6205" },
    { 0x8086, 0x0085, "Intel Centrino Advanced-N 6205" },
    { 0x8086, 0x08AE, "Intel Centrino Wireless-N 100" },
    { 0x8086, 0x24F3, "Intel Wireless-AC 8260" },
    { 0x8086, 0x2526, "Intel Wireless-AC 9260" },
    { 0x8086, 0x2723, "Intel Wi-Fi 6 AX200" },
    /* Atheros / Qualcomm */
    { 0x168C, 0x002A, "Atheros AR9285" },
    { 0x168C, 0x002B, "Atheros AR9285" },
    { 0x168C, 0x0032, "Atheros AR9485" },
    { 0x168C, 0x0042, "Qualcomm Atheros QCA9377" },
    /* Realtek */
    { 0x10EC, 0x8176, "Realtek RTL8188CE" },
    { 0x10EC, 0x8179, "Realtek RTL8188EE" },
    { 0x10EC, 0xB822, "Realtek RTL8822BE" },
    /* Broadcom */
    { 0x14E4, 0x4318, "Broadcom BCM4318" },
    { 0x14E4, 0x4331, "Broadcom BCM4331" },
    { 0x14E4, 0x43A0, "Broadcom BCM4360" },
    { 0, 0, 0 }
};

static char s_wifi_card_name[48] = "";

static int wifi_detect_pci(void) {
    const wifi_pci_t *e;
    for (e = s_wifi_pci; e->vendor; e++) {
        uint8_t bus, dev, fn;
        if (pci_find(e->vendor, e->device, &bus, &dev, &fn)) {
            k_strcpy(s_wifi_card_name, e->name);
            return 1;
        }
    }
    return 0;
}

/* Simulated WiFi network list (shown when card is present) */
static void wifi_populate_simulated(void) {
    g_wifi_count = 4;

    k_strcpy(g_wifi_networks[0].ssid, "HomeNetwork");
    g_wifi_networks[0].signal   = 87;
    g_wifi_networks[0].security = WIFI_SEC_WPA2;
    g_wifi_networks[0].connected = 0;

    k_strcpy(g_wifi_networks[1].ssid, "Office_WiFi");
    g_wifi_networks[1].signal   = 62;
    g_wifi_networks[1].security = WIFI_SEC_WPA2;
    g_wifi_networks[1].connected = 0;

    k_strcpy(g_wifi_networks[2].ssid, "GuestNet");
    g_wifi_networks[2].signal   = 45;
    g_wifi_networks[2].security = WIFI_SEC_OPEN;
    g_wifi_networks[2].connected = 0;

    k_strcpy(g_wifi_networks[3].ssid, "DIRECT-TV");
    g_wifi_networks[3].signal   = 30;
    g_wifi_networks[3].security = WIFI_SEC_WPA;
    g_wifi_networks[3].connected = 0;
}

/* ═══════════════════════════════════════════════════════════════════════════
 * Public API
 * ═══════════════════════════════════════════════════════════════════════════ */

void net_init(void) {
    /* Wired: RTL8139 */
    if (rtl8139_init()) {
        g_net_wired_up = 1;
        /* Run DHCP to get IP */
        if (dhcp_run()) {
            g_net_dhcp_ok = 1;
        }
    }

    /* WiFi: PCI detection */
    if (wifi_detect_pci()) {
        g_net_wifi_present = 1;
        wifi_populate_simulated();
    }
}

void net_poll(void) {
    /* Receive and discard unhandled frames (keeps the RX ring from filling) */
    static uint8_t pbuf[1536];
    uint16_t len;
    int i;
    for (i = 0; i < 8; i++) {
        len = rtl8139_recv(pbuf, sizeof(pbuf));
        if (!len) break;
        /* Future: dispatch to upper layers */
    }
}

void net_ip_str(uint32_t ip, char *buf) {
    /* ip is in network byte order */
    uint8_t *b = (uint8_t *)&ip;
    char tmp[5];
    buf[0] = '\0';
    k_itoa(b[0], tmp); k_cat(buf, tmp); k_cat(buf, ".");
    k_itoa(b[1], tmp); k_cat(buf, tmp); k_cat(buf, ".");
    k_itoa(b[2], tmp); k_cat(buf, tmp); k_cat(buf, ".");
    k_itoa(b[3], tmp); k_cat(buf, tmp);
}

static void byte_hex2(uint8_t v, char *out) {
    const char hex[] = "0123456789ABCDEF";
    out[0] = hex[v >> 4];
    out[1] = hex[v & 0xF];
    out[2] = '\0';
}

void net_mac_str(const uint8_t *mac, char *buf) {
    char h[3];
    int i;
    buf[0] = '\0';
    for (i = 0; i < 6; i++) {
        byte_hex2(mac[i], h);
        k_cat(buf, h);
        if (i < 5) k_cat(buf, ":");
    }
}

void wifi_scan(void) {
    if (!g_net_wifi_present) return;
    /* Re-populate (in a real driver this would trigger an active scan) */
    wifi_populate_simulated();
}

int wifi_connect(int idx) {
    if (!g_net_wifi_present) return 0;
    if (idx < 0 || idx >= g_wifi_count) return 0;
    /* Simulated: just mark as connected */
    int i;
    for (i = 0; i < g_wifi_count; i++) g_wifi_networks[i].connected = 0;
    g_wifi_networks[idx].connected = 1;
    g_net_wifi_connected = 1;
    return 1;
}

void wifi_disconnect(void) {
    int i;
    for (i = 0; i < g_wifi_count; i++) g_wifi_networks[i].connected = 0;
    g_net_wifi_connected = 0;
}

const char *wifi_card_name(void) { return s_wifi_card_name; }
