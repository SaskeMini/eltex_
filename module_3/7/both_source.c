#include "tcp.h"

int send_all(int sockfd, const void *buf, int len) {
    ssize_t total = 0;
    const char *temp_buf = (const char *)buf;
    while (total < len) {
        ssize_t sent = send(sockfd, temp_buf + total, len - total, MSG_NOSIGNAL);
        if (sent <= 0) return -1;
        total += sent;
    }
    return 0;
}

char* read_file(int fd, fd_set *master_fds, int *res_len){
    char buf[1] = {0};
    while (buf[0] != '\n'){
        ssize_t n = recv(fd, buf, sizeof(buf), 0);
        if (n <= 0) {
            printf("Error client");
            close(fd);
            FD_CLR(fd, master_fds);
            return NULL;
        }
        if (buf[0] != '\n'){
            *res_len = *res_len * 10 + (buf[0] - '0');
        }
    }

    char *buf2 = malloc(*res_len);
    int total_read = 0;
    while (total_read < *res_len){
        ssize_t n = recv(fd, buf2 + total_read, *res_len - total_read, 0);
        if (n <= 0) {
            printf("Error client\n");
            close(fd);
            FD_CLR(fd, master_fds);
            free(buf2);
            return NULL;
        } 
        total_read += n;
    }
    return buf2;
}


int create_server_socket() {
    int server_fd;
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    listen(server_fd, SOMAXCONN);
    return server_fd;
}