#ifndef NETPROBE_PARSER_H
#define NETPROBE_PARSER_H

#include <stdint.h>
#include <stdio.h>
#include <arpa/inet.h>

#define ETH_ALEN 6

/* Ethernet II */
struct eth_hdr {
    uint8_t  dst[ETH_ALEN];
    uint8_t  src[ETH_ALEN];
    uint16_t ethertype; /* big-endian */
} __attribute__((packed));

/* IPv4 header (no options) */
struct ipv4_hdr {
    uint8_t  ihl_version; /* version(4) + IHL(4) */
    uint8_t  tos;
    uint16_t tot_len;
    uint16_t id;
    uint16_t frag_off;
    uint8_t  ttl;
    uint8_t  protocol;    /* TCP=6, UDP=17, ICMP=1 */
    uint16_t check;
    uint32_t saddr;
    uint32_t daddr;
} __attribute__((packed));

/* TCP header (no options) */
struct tcp_hdr {
    uint16_t src_port;
    uint16_t dst_port;
    uint32_t seq;
    uint32_t ack_seq;
    uint8_t  off_res;   /* data offset (4) + reserved(4) */
    uint8_t  flags;
    uint16_t window;
    uint16_t check;
    uint16_t urg_ptr;
} __attribute__((packed));

/* UDP header */
struct udp_hdr {
    uint16_t src_port;
    uint16_t dst_port;
    uint16_t len;
    uint16_t check;
} __attribute__((packed));

static inline const char* ethertype_to_str(uint16_t et)
{
    switch (et) {
        case 0x0800: return "IPv4";
        case 0x86DD: return "IPv6";
        case 0x0806: return "ARP";
        default:     return "Other";
    }
}

static inline void print_mac(const uint8_t mac[6], char* buf, size_t buflen)
{
    snprintf(buf, buflen, "%02x:%02x:%02x:%02x:%02x:%02x",
        mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

#endif /* NETPROBE_PARSER_H */
