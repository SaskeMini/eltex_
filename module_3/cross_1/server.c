#include "cross1.h"
#include <netinet/ip.h>
#include <netinet/udp.h>

static volatile sig_atomic_t stop_flag = 0;

static void On_Signal(int sig) {
    (void)sig;
    stop_flag = 1;
}

static void Send_Message(Serv *srv, uint32_t dst_ip, uint16_t dst_port, char *payload) {
    char packet[MAX_PACKET_SIZE];

    struct sockaddr_in dst_addr;
    memset(&dst_addr, 0, sizeof(dst_addr));
    dst_addr.sin_family = AF_INET;
    dst_addr.sin_addr.s_addr = dst_ip;
    dst_addr.sin_port = htons(dst_port);

    struct udphdr *udph = (struct udphdr *)(packet);

    size_t data_len = strlen(payload);
    size_t packet_len = sizeof(struct udphdr) + data_len;

    udph->uh_sport = htons(DST_PORT);
    udph->uh_dport = htons(dst_port);
    udph->uh_ulen = htons(data_len + sizeof(struct udphdr));
    udph->uh_sum = 0;

    memcpy(packet + sizeof(struct udphdr), payload, data_len);

    if (sendto(srv->sockfd, packet, packet_len, 0, (struct sockaddr *)&dst_addr, sizeof(dst_addr)) != (ssize_t)packet_len) { perror("sendto"); }
}

static void Change_Message(Serv *srv, const char *buf, size_t received_bytes) {
    const struct iphdr *iph = (const struct iphdr *)buf;
    size_t ip_off = (size_t)iph->ihl * 4;
    if (received_bytes < ip_off + sizeof(struct udphdr)) return;

    const struct udphdr *udph = (const struct udphdr *)(buf + ip_off);
    char *payload = (char *)(buf + ip_off + sizeof(struct udphdr));
    size_t payload_len = received_bytes - ip_off - sizeof(struct udphdr);

    uint16_t dst_port = ntohs(udph->uh_dport);
    if (dst_port != DST_PORT) return;

    uint16_t src_port = ntohs(udph->uh_sport);
    if (src_port == DST_PORT) return;

    uint32_t src_ip = iph->saddr;

    if (payload_len >= PAYLOAD_MAX) payload_len = PAYLOAD_MAX - 1;
    char msg[PAYLOAD_MAX];
    memcpy(msg, payload, payload_len);
    msg[payload_len] = '\0';
    msg[strcspn(msg, "\n")] = '\0';

    int idx = -1;
    for (int i = 0; i < srv->client_count; i++) { 
        if (srv->messages[i].src_ip == src_ip && srv->messages[i].src_port == src_port){
            idx = i;
            break;
        }
    }

    if (strcmp(msg, "CLOSE") == 0 || strcmp(msg, "exit") == 0) {
        printf("Client №%d CLOSE, client count: %d\n", idx, srv->client_count - 1);
        if (idx != -1) {
            srv->messages[idx] = srv->messages[srv->client_count - 1];
            srv->client_count--;
        }
        return;
    }

    if (idx == -1) {
        if (srv->client_count >= MAX_CLIENTS) return;
        idx = srv->client_count++;
        srv->messages[idx].src_ip = src_ip;
        srv->messages[idx].src_port = src_port;
        srv->messages[idx].count = 0;
    }

    srv->messages[idx].count++;

    char new_payload[PAYLOAD_MAX + 32];
    snprintf(new_payload, sizeof(new_payload), "%s %d\n", msg, srv->messages[idx].count);

    Send_Message(srv, src_ip, src_port, new_payload);
}

int main() {
    Serv srv;
    memset(&srv, 0, sizeof(srv));

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = On_Signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if (sigaction(SIGINT, &sa, NULL) < 0 || sigaction(SIGTERM, &sa, NULL) < 0) {
        perror("sigaction");
        return 1;
    }

    memset(&srv.cliaddr, 0, sizeof(srv.cliaddr));
    srv.cliaddr.sin_family = AF_INET;
    srv.cliaddr.sin_port = htons(DST_PORT);
    srv.cliaddr.sin_addr.s_addr = htonl(INADDR_ANY);

    srv.sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_UDP);
    if (srv.sockfd < 0) {
        perror("socket");
        close(srv.sockfd);
        exit(1);
    }

    char buf[MAX_PACKET_SIZE];
    while (!stop_flag) {
        srv.client_size = sizeof(srv.cliaddr);
        ssize_t received_bytes = recvfrom(srv.sockfd, buf, MAX_PACKET_SIZE, 0, (struct sockaddr *)&srv.cliaddr, &srv.client_size);
        if (received_bytes < 0) {
            if (errno == EINTR) continue;
            perror("recvfrom");
            break;
        }
        if (received_bytes > 0) { Change_Message(&srv, buf, (size_t)received_bytes); }
    }

    for (int i = 0; i < srv.client_count; i++) { Send_Message(&srv, srv.messages[i].src_ip, srv.messages[i].src_port, "CLOSE"); }
    close(srv.sockfd);
    return 0;
}