#include "tcp.h"
#define BUF_SIZE 1024

int main(){
    int server_fd = create_server_socket();
    int max_fd = server_fd;
    fd_set read_fds, master_fds;
    FD_ZERO(&master_fds);
    FD_SET(server_fd, &master_fds);

    while (1) {
        read_fds = master_fds;
        if (select(max_fd + 1, &read_fds, NULL, NULL, NULL) < 0) break;

        for (int fd = 0; fd <= max_fd; fd++) {
            if (!FD_ISSET(fd, &read_fds)) continue;

            if (fd == server_fd) {
                int client_fd = accept(server_fd, NULL, NULL);
                if (client_fd < 0) {
                    perror("accept");
                    continue;
                }
                FD_SET(client_fd, &master_fds);
                if (client_fd > max_fd) max_fd = client_fd;
                printf("Connected: fd=%d\n", client_fd);
            } else {
                char *buf2;
                int res_len = 0;
                buf2 = read_file(fd, &master_fds, &res_len);
                if (!buf2){ continue; }
                printf("Received file, send to other clients\n");
                char len_file[64];
                int len_to_send = snprintf(len_file, sizeof(len_file), "%d\n", res_len);

                for (int fd2 = 0; fd2 <= max_fd; fd2++) {
                    if (fd == fd2 || !FD_ISSET(fd2, &master_fds) || fd2 == server_fd){ continue; }
                    if (send_all(fd2, len_file, len_to_send) < 0 || send_all(fd2, buf2, res_len) < 0) {
                        printf("Error client");
                        close(fd2);
                        FD_CLR(fd2, &master_fds);
                    }
                }

                free(buf2);
            }
        }
    }
    close(server_fd);
}
