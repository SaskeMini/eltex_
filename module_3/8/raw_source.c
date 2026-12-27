#include "raw.h"

static volatile sig_atomic_t running = 1;

static void sig_handler(int sig) {
    (void)sig;
    running = 0;
}

static int check_filter(const SnifferConfig *cfg, uint16_t s_port, uint16_t d_port) {
    if (cfg->mode == 1) return (s_port == cfg->port || d_port == cfg->port);
    if (cfg->mode == 2) return (s_port == 53 || d_port == 53);
    return 0;
}

static void print_entry(int num, double t, const struct ethhdr *eth, const struct iphdr *ip, const struct udphdr *udp) {
    char sip[INET_ADDRSTRLEN];
    char dip[INET_ADDRSTRLEN];
    struct in_addr sa = { .s_addr = ip->saddr };
    struct in_addr da = { .s_addr = ip->daddr };

    if (!inet_ntop(AF_INET, &sa, sip, sizeof(sip))) return;
    if (!inet_ntop(AF_INET, &da, dip, sizeof(dip))) return;

    printf("Num: %d\n Time: %.6fs\n Mac address sender: %02x:%02x:%02x:%02x:%02x:%02x\nMac address reciever: %02x:%02x:%02x:%02x:%02x:%02x\nIP sender: %s:%u\nIP reciever:%s:%u\n",
           num, t, eth->h_source[0], eth->h_source[1], eth->h_source[2], eth->h_source[3], eth->h_source[4], eth->h_source[5],
           eth->h_dest[0], eth->h_dest[1], eth->h_dest[2], eth->h_dest[3], eth->h_dest[4], eth->h_dest[5],
           sip, ntohs(udp->source), dip, ntohs(udp->dest));

    fflush(stdout);
}

int run_sniffer(const SnifferConfig *cfg) {

    if (!cfg) { fprintf(stderr, "config\n"); return 1; }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sig_handler;
    if (sigaction(SIGINT, &sa, NULL) < 0) { fprintf(stderr, "signal\n"); return 1; }

    int sock = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL));
    if (sock < 0) { fprintf(stderr, "socket\n"); return 1; }

    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    if (strlen(cfg->iface) >= IFNAMSIZ) {
        fprintf(stderr, "iface\n");
        close(sock);
        return 1;
    }
    strcpy(ifr.ifr_name, cfg->iface);

    if (ioctl(sock, SIOCGIFINDEX, &ifr) < 0) {
        fprintf(stderr, "ioctl\n");
        close(sock);
        return 1;
    }

    struct sockaddr_ll sll;
    memset(&sll, 0, sizeof(sll));
    sll.sll_family = AF_PACKET;
    sll.sll_ifindex = ifr.ifr_ifindex;
    sll.sll_protocol = htons(ETH_P_ALL);

    if (bind(sock, (struct sockaddr *)&sll, sizeof(sll)) < 0) {
        fprintf(stderr, "bind\n");
        close(sock);
        return 1;
    }

    uint8_t buf[65536];
    struct timespec t0, t1;
    if (clock_gettime(CLOCK_MONOTONIC, &t0) < 0) {
        fprintf(stderr, "time\n");
        close(sock);
        return 1;
    }

    int count = 0;
    while (running) {
        ssize_t len = recvfrom(sock, buf, sizeof(buf), 0, NULL, NULL);
        if (len < 0) {
            if (errno == EINTR) continue;
            fprintf(stderr, "recv\n");
            close(sock);
            return 1;
        }

        if ((size_t)len < sizeof(struct ethhdr)) continue;
        const struct ethhdr *eth = (const struct ethhdr *)buf;
        if (ntohs(eth->h_proto) != ETH_P_IP) continue;

        size_t ip_off = sizeof(struct ethhdr);
        if ((size_t)len < ip_off + sizeof(struct iphdr)) continue;
        const struct iphdr *ip = (const struct iphdr *)(buf + ip_off);
        if (ip->ihl < 5 || ip->protocol != IPPROTO_UDP) continue;

        size_t udp_off = ip_off + (size_t)ip->ihl * 4;
        if ((size_t)len < udp_off + sizeof(struct udphdr)) continue;
        const struct udphdr *udp = (const struct udphdr *)(buf + udp_off);

        uint16_t s_port = ntohs(udp->source);
        uint16_t d_port = ntohs(udp->dest);
        if (!check_filter(cfg, s_port, d_port)) continue;

        if (clock_gettime(CLOCK_MONOTONIC, &t1) < 0) {
            fprintf(stderr, "time\n");
            close(sock);
            return 1;
        }

        double elapsed = (t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9;
        count++;
        print_entry(count, elapsed, eth, ip, udp);
    }

    if (close(sock) < 0) {
        fprintf(stderr, "close\n");
        return 1;
    }
    return 0;
}