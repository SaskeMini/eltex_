#include "udp.h"

int main()
{
    int sockfd;
    char buffer[1000];
    char message[1000];

    if((sockfd = socket(PF_INET, SOCK_DGRAM, 0)) < 0){
        perror(NULL);
        exit(1);
    }

    struct sockaddr_in servaddr;
    bzero(&servaddr, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(PORT);
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    if(bind(sockfd, (struct sockaddr *) &servaddr, sizeof(servaddr)) < 0){
        perror(NULL);
        close(sockfd);
        exit(1);
    }

    int broadcastEnable = 1;
    if (setsockopt(sockfd, SOL_SOCKET, SO_BROADCAST, &broadcastEnable, sizeof(broadcastEnable)) < 0) {
        perror("setsockopt");
        exit(1);
    }
    struct sockaddr_in broadcast_addr;
    bzero(&broadcast_addr, sizeof(broadcast_addr));
    broadcast_addr.sin_family = AF_INET;
    broadcast_addr.sin_port = htons(PORT);
    broadcast_addr.sin_addr.s_addr = inet_addr(BROADCAST_IP);

    snprintf(message, sizeof(message), "New user");
    sendto(sockfd, message, strlen(message), 0, (struct sockaddr *)&broadcast_addr, sizeof(broadcast_addr));

    pid_t pid = fork();
    struct sockaddr_in cliaddr;

    if (pid < 0) {
        perror("fork");
        close(sockfd);
        exit(1);
    }

    if (pid == 0) {
        socklen_t clilen = sizeof(cliaddr);
        while (1) {
            int n = recvfrom(sockfd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *)&cliaddr, &clilen);
            if (n > 0) {
                buffer[n] = '\0';
                if (is_my_ip(cliaddr.sin_addr)) {
                    continue;
                }
                printf("%s\n", buffer);
                fflush(stdout);
            }
        }
    } 
    else {
        while (fgets(buffer, sizeof(buffer), stdin) != NULL) {
            buffer[strcspn(buffer, "\n")] = 0;
            if (strcmp(buffer, "/exit") == 0) { break; }

            if (strlen(buffer) > 0) { sendto(sockfd, buffer, strlen(buffer), 0, (struct sockaddr *)&broadcast_addr, sizeof(broadcast_addr));}
        }

        strcpy(message, "Client off");
        sendto(sockfd, message, strlen(message), 0, (struct sockaddr *)&broadcast_addr, sizeof(broadcast_addr));

        kill(pid, SIGTERM);
        close(sockfd);
    }
    return 0;
}