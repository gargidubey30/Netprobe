#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <linux/if_packet.h>
#include <netinet/ether.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>

#include "parser.h"

static volatile sig_atomic_t keep_running = 1;

static void handle_sigint(int sig) {
    (void)sig;
    keep_running = 0;
}

static void print_ipv4_addr(uint32_t addr, char* buf, size_t buflen) {
    struct in_addr a;
    a.s_addr = addr;
    snprintf(buf, buflen, "%s", inet_ntoa(a));
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <iface>\n", argv[0]);
        fprintf(stderr, "Example: sudo %s wlan0\n", argv[0]);
        return 1;
    }

    const char* ifname = argv[1];
    int sockfd;
    if ((sockfd = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL))) < 0) {
        perror("socket");
        return 1;
    }

    /* Bind to interface */
    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, ifname, IFNAMSIZ-1);
    if (ioctl(sockfd, SIOCGIFINDEX, &ifr) < 0) {
        perror("ioctl SIOCGIFINDEX");
        close(sockfd);
        return 1;
    }

    struct sockaddr_ll sll;
    memset(&sll, 0, sizeof(sll));
    sll.sll_family = AF_PACKET;
    sll.sll_ifindex = ifr.ifr_ifindex;
    sll.sll_protocol = htons(ETH_P_ALL);
    if (bind(sockfd, (struct sockaddr*)&sll, sizeof(sll)) < 0) {
        perror("bind");
        close(sockfd);
        return 1;
    }

    /* Optional: set promiscuous mode */
    struct packet_mreq mreq;
    memset(&mreq, 0, sizeof(mreq));
    mreq.mr_ifindex = ifr.ifr_ifindex;
    mreq.mr_type = PACKET_MR_PROMISC;
    if (setsockopt(sockfd, SOL_PACKET, PACKET_ADD_MEMBERSHIP, &mreq, sizeof(mreq)) < 0) {
        perror("setsockopt PROMISC (continuing anyway)");
    }

    signal(SIGINT, handle_sigint);
    fprintf(stdout, "NetProbe capture started on %s. Press Ctrl+C to stop.\n", ifname);

    FILE* log = fopen("packets.log", "w");
    if (!log) {
        perror("fopen packets.log");
        close(sockfd);
        return 1;
    }
    fprintf(log, "timestamp,eth_src,eth_dst,ethertype,proto,ip_src,ip_dst,src_port,dst_port,len\n");

    uint8_t buffer[65535];
    size_t pkt_count = 0, last_count = 0;
    time_t t0 = time(NULL), last = t0;

    while (keep_running) {
        ssize_t n = recvfrom(sockfd, buffer, sizeof(buffer), 0, NULL, NULL);
        if (n < 0) {
            if (errno == EINTR) break;
            perror("recvfrom");
            continue;
        }

        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        double ts_sec = ts.tv_sec + ts.tv_nsec / 1e9;

        if ((size_t)n < sizeof(struct eth_hdr)) continue;
        struct eth_hdr *eth = (struct eth_hdr*)buffer;
        uint16_t etype = ntohs(eth->ethertype);

        char srcmac[32], dstmac[32];
        print_mac(eth->src, srcmac, sizeof(srcmac));
        print_mac(eth->dst, dstmac, sizeof(dstmac));

        const char* proto = "-";
        char ipsrc[64] = "-", ipdst[64] = "-";
        uint16_t sport = 0, dport = 0;

        if (etype == 0x0800) { /* IPv4 */
            if ((size_t)n < sizeof(struct eth_hdr) + sizeof(struct ipv4_hdr)) goto write_line;
            struct ipv4_hdr* ip = (struct ipv4_hdr*)(buffer + sizeof(struct eth_hdr));
            uint8_t ihl = (ip->ihl_version & 0x0F) * 4;
            if ((size_t)n < sizeof(struct eth_hdr) + ihl) goto write_line;

            print_ipv4_addr(ip->saddr, ipsrc, sizeof(ipsrc));
            print_ipv4_addr(ip->daddr, ipdst, sizeof(ipdst));

            if (ip->protocol == 6) { /* TCP */
                proto = "TCP";
                if ((size_t)n >= sizeof(struct eth_hdr) + ihl + sizeof(struct tcp_hdr)) {
                    struct tcp_hdr* tcp = (struct tcp_hdr*)(buffer + sizeof(struct eth_hdr) + ihl);
                    sport = ntohs(tcp->src_port);
                    dport = ntohs(tcp->dst_port);
                }
            } else if (ip->protocol == 17) { /* UDP */
                proto = "UDP";
                if ((size_t)n >= sizeof(struct eth_hdr) + ihl + sizeof(struct udp_hdr)) {
                    struct udp_hdr* udp = (struct udp_hdr*)(buffer + sizeof(struct eth_hdr) + ihl);
                    sport = ntohs(udp->src_port);
                    dport = ntohs(udp->dst_port);
                }
            } else if (ip->protocol == 1) {
                proto = "ICMP";
            } else {
                proto = "IPv4-Other";
            }
        } else if (etype == 0x0806) {
            proto = "ARP";
        } else if (etype == 0x86DD) {
            proto = "IPv6";
        } else {
            proto = "Other";
        }

write_line:
        fprintf(log, "%.6f,%s,%s,%s,%s,%s,%s,%u,%u,%zd\n",
            ts_sec, srcmac, dstmac, ethertype_to_str(etype), proto,
            ipsrc, ipdst, sport, dport, n);
        pkt_count++;

        time_t now = time(NULL);
        if (now - last >= 1) {
            size_t pps = pkt_count - last_count;
            fprintf(stdout, "[%ld] %zu packets/sec (total=%zu)\n", now, pps, pkt_count);
            fflush(stdout);
            last = now;
            last_count = pkt_count;
        }
    }

    time_t t1 = time(NULL);
    double dur = difftime(t1, t0);
    fprintf(stdout, "Stopped. Captured %zu packets over %.1f s (%.1f pkt/s avg).\n",
        pkt_count, dur > 0 ? dur : 1.0, pkt_count / (dur > 0 ? dur : 1.0));

    fclose(log);
    close(sockfd);
    return 0;
}
