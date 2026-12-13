#include "tcp.h"

int read_all(int file_fd, char *buf, size_t len) {
    size_t total = 0;
    while (total < len) {
        ssize_t n = read(file_fd, buf + total, len - total);
        if (n <= 0) return -1;
        total += n;
    }
    return 0;
}

int write_all(int file_fd, const char *buf, size_t len) {
    size_t total = 0;
    while (total < len) {
        ssize_t n = write(file_fd, buf + total, len - total);
        if (n <= 0) return -1;
        total += n;
    }
    return 0;
}

int upload_file(int sockfd, const char *filepath) {
    int file_fd = open(filepath, O_RDONLY);
    if (file_fd < 0) {
        perror("open");
        return -1;
    }

    off_t file_size = lseek(file_fd, 0, SEEK_END);
    if (file_size <= 0) {
        perror("lseek");
        close(file_fd);
        return -1;
    }
    lseek(file_fd, 0, SEEK_SET);

    char *file_buf = malloc(file_size);
    if (!file_buf) {
        perror("malloc");
        close(file_fd);
        return -1;
    }

    if (read_all(file_fd, file_buf, (size_t)file_size) < 0) {
        perror("read");
        free(file_buf);
        close(file_fd);
        return -1;
    }
    close(file_fd);

    char header[64];
    int header_len = snprintf(header, sizeof(header), "%ld\n", (long)file_size);

    if (send_all(sockfd, header, header_len) < 0 ||
        send_all(sockfd, file_buf, (int)file_size) < 0) {
        printf("Error\n");
        free(file_buf);
        return -1;
    }

    free(file_buf);
    return 0;
}

int main() {
    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in serv_addr = {0};
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);

    if (inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr) <= 0) {
        perror("inet_pton");
        close(sock_fd);
        exit(EXIT_FAILURE);
    }

    if (connect(sock_fd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("connect");
        close(sock_fd);
        exit(EXIT_FAILURE);
    }

    printf("Подключено к серверу. Введите путь к файлу для отправки (или 'exit'):\n");

    struct pollfd fds[2];
    fds[0].fd = STDIN_FILENO;
    fds[0].events = POLLIN;

    fds[1].fd = sock_fd;
    fds[1].events = POLLIN;

    fd_set empty_fds;
    FD_ZERO(&empty_fds);
    FD_SET(sock_fd, &empty_fds);

    int received_count = 0;

    while (1) {
        int ret = poll(fds, 2, -1);
        if (ret < 0) {
            perror("poll");
            break;
        }
        if (fds[0].revents & POLLIN) {
            char filepath[512];
            ssize_t bytes_read = read(STDIN_FILENO, filepath, sizeof(filepath) - 1);
            if (bytes_read <= 0) { break; }
            filepath[bytes_read] = '\0';
            filepath[strcspn(filepath, "\r\n")] = '\0';

            if (strcmp(filepath, "exit") == 0) { break; }
            if (strlen(filepath) > 0) { upload_file(sock_fd, filepath); }
        }

        if (fds[1].revents & (POLLIN | POLLHUP | POLLERR)) {
            int res_len = 0;
            char *file_data = read_file(sock_fd, &empty_fds, &res_len);
            if (!file_data) {
                printf("\nServer end.\n");
                break;
            }

            received_count++;
            char out_name[64];
            snprintf(out_name, sizeof(out_name), "received_%d.dat", received_count);
            int out_fd = open(out_name, O_WRONLY | O_CREAT | O_TRUNC, RIGHTS);
            if (out_fd >= 0) {
                if (write_all(out_fd, file_data, (size_t)res_len) == 0) { printf("\nПолучен новый файл '%s'\n", out_name); } 
                else { perror("write"); }
                close(out_fd);
            } 
            else { perror("open"); }

            free(file_data);
        }
    }

    if (FD_ISSET(sock_fd, &empty_fds)) { close(sock_fd); }
    return 0;
}