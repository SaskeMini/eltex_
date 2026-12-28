#include "cross1.h"
#include <pthread.h>
#include <netinet/ip.h>
#include <netinet/udp.h>


static int Send_Raw(Cli *cli, const char *payload) {
    char packet[MAX_PACKET_SIZE];
    struct udphdr *udph = (struct udphdr *)packet;
    size_t data_len = strlen(payload);
    size_t packet_len = sizeof(struct udphdr) + data_len;

    udph->uh_sport = htons(cli->local_port);
    udph->uh_dport = htons(DST_PORT);
    udph->uh_ulen = htons(data_len + sizeof(struct udphdr));
    udph->uh_sum = 0;
    memcpy(packet + sizeof(struct udphdr), payload, data_len);

    ssize_t sent = sendto(cli->sockfd, packet, packet_len, 0, (struct sockaddr *)&cli->srv_addr, sizeof(cli->srv_addr));
    return sent == (ssize_t)packet_len ? 0 : -1;
}

static void* Send_Message(void* arg) {
    Cli *cli = (Cli *)arg;
    char sendline[1024];

    while (!cli->stop) {
        if (!fgets(sendline, sizeof(sendline), stdin)) { cli->stop = 1; break; }
        if (Send_Raw(cli, sendline) != 0) { cli->stop = 1; break; }
        if (strcmp(sendline, "exit\n") == 0) { cli->stop = 1; break; }
    }

    kill(getpid(), SIGUSR1);
    return NULL;
}

static void* Read_Message(void* arg) {
    Cli *cli = (Cli *)arg;
    char buf[MAX_PACKET_SIZE];

    while (!cli->stop) {
        cli->from_len = sizeof(cli->from_addr);
        ssize_t n = recvfrom(cli->sockfd, buf, sizeof(buf), 0, (struct sockaddr *)&cli->from_addr, &cli->from_len);
        if (n < 0) {
            if (errno == EINTR) continue;
            cli->stop = 1;
            break;
        }

        if ((size_t)n < sizeof(struct iphdr)) continue;

        const struct iphdr *iph = (const struct iphdr *)buf;
        size_t ip_off = (size_t)iph->ihl * 4;
        if ((size_t)n < ip_off + sizeof(struct udphdr)) continue;

        const struct udphdr *udph = (const struct udphdr *)(buf + ip_off);

        if (iph->saddr != cli->srv_ip) continue;
        if (ntohs(udph->uh_sport) != DST_PORT) continue;
        if (ntohs(udph->uh_dport) != cli->local_port) continue;

        char *payload = buf + ip_off + sizeof(struct udphdr);
        size_t payload_len = (size_t)n - ip_off - sizeof(struct udphdr);
        if (payload_len >= sizeof(buf)) payload_len = sizeof(buf) - 1;

        char recvline[1024];
        if (payload_len >= sizeof(recvline)) payload_len = sizeof(recvline) - 1;
        memcpy(recvline, payload, payload_len);
        recvline[payload_len] = '\0';

        if (strcmp(recvline, "CLOSE") == 0){
            Send_Raw(cli, "CLOSE");
            close(cli->sockfd);
            exit(0);
        }

        printf("Server: %s", recvline);
        fflush(stdout);
    }

    kill(getpid(), SIGUSR1);
    return NULL;
}

int main(int argc, char **argv) {
    Cli cli;
    memset(&cli, 0, sizeof(cli));
    pthread_t readd, sendd;

    if (argc < 2 || argc > 3) { fprintf(stderr, "args\n"); return 0; }

    if ((cli.sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_UDP)) < 0) { perror("socket"); return 0; }

    memset(&cli.srv_addr, 0, sizeof(cli.srv_addr));
    cli.srv_addr.sin_family = AF_INET;
    cli.srv_addr.sin_port = htons(DST_PORT);
    if (inet_aton(argv[1], &cli.srv_addr.sin_addr) == 0) {
        fprintf(stderr, "Incorrect IP\n");
        close(cli.sockfd);
        return 0;
    }
    cli.srv_ip = cli.srv_addr.sin_addr.s_addr;

    if (argc == 3) { cli.local_port = (uint16_t)atoi(argv[2]); }
    else { cli.local_port = (uint16_t)(DST_PORT + (getpid() % 10000)); }

    if (cli.local_port == DST_PORT) { cli.local_port++; }

    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGINT);
    sigaddset(&set, SIGTERM);
    sigaddset(&set, SIGUSR1);

    pthread_sigmask(SIG_BLOCK, &set, NULL);
    pthread_create(&sendd, NULL, Send_Message, &cli);
    pthread_create(&readd, NULL, Read_Message, &cli);

    int sig;
    sigwait(&set, &sig);
    cli.stop = 1;

    pthread_cancel(sendd);
    pthread_cancel(readd);

    pthread_join(sendd, NULL);
    pthread_join(readd, NULL);

    Send_Raw(&cli, "CLOSE");
    close(cli.sockfd);
    return 0;
}