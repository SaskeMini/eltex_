#include "cross2.h"

int main(){
    DRV *all_drv = malloc(sizeof(DRV) * MAX_DRV);
    int curr_len_drv = 0;

    char buff[MAX_LEN_STR];

    while(1){
        if (fgets(buff, sizeof(buff), stdin) != NULL) {
            size_t len = strlen(buff);
            if (len > 0 && buff[len - 1] == '\n') { buff[len - 1] = '\0'; }
            else {
                clear_stdin();
                printf("Incorrect command!\n");
                continue;
            }
        }
        if (strcmp(buff, "create_driver") == 0){
            create_driver_process(all_drv, curr_len_drv);
            curr_len_drv++;
        }

        else if (strcmp(buff, "get_drivers") == 0){ get_drivers(all_drv, curr_len_drv); }

        else if (strncmp(buff, "get_status ", 11) == 0){
            pid_t pid_to_task;
            int n;
            if (sscanf(buff, "get_status %d%n", &pid_to_task, &n) == 1) {
                if (buff[n] == '\0' || (buff[n] == '\n' && buff[n + 1] == '\0')) {
                    get_status(pid_to_task, all_drv, curr_len_drv);
                }
            }
        }
        else if (strncmp(buff, "send_task ", 10) == 0){
            pid_t pid_to_task;
            unsigned int time_to_task;
            int n;
            if (sscanf(buff, "send_task %d %u%n", &pid_to_task, &time_to_task, &n) == 2) {
                if (buff[n] == '\0' || (buff[n] == '\n' && buff[n + 1] == '\0')) {
                    int check = 0;
                    for (int i = 0; i < curr_len_drv; i++) {
                        if (all_drv[i].dr_pid == (pid_t)pid_to_task) {
                            check = 1;

                            Msg m;
                            m.cmd = 1;
                            m.task_time = time_to_task;

                            if (write(all_drv[i].sock_fd, &m, sizeof(m)) == -1){
                                perror("write");
                                exit(EXIT_FAILURE);
                            }

                            DRV to_read;
                            if (read(all_drv[i].sock_fd, &to_read, sizeof(to_read)) == -1){
                                perror("read");
                                exit(EXIT_FAILURE);
                            }
                            if (to_read.status == 0) {
                                printf("Busy %u\n", to_read.timer);
                            }
                            break;
                        }
                    }
                    if (!check) printf("Incorrect pid\n");
                }
            }
        } 
        else {
            printf("Incorrect\n");
        }
    }
    free(all_drv);
    return 0;
}

void clear_stdin(){
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF);
}

void get_status(pid_t pid_driver, DRV *all_drv, int curr_len_drv){
    if (curr_len_drv == 0) { printf("No any drivers\n"); return; }
    for (int i = 0; i < curr_len_drv; i++){ 
        if (all_drv[i].dr_pid == pid_driver){
            Msg m;
            m.cmd = 2;
            m.task_time = 0;
            if (write(all_drv[i].sock_fd, &m, sizeof(m)) == -1){
                perror("write");
                exit(EXIT_FAILURE);
            }

            DRV res;
            if (read(all_drv[i].sock_fd, &res, sizeof(res)) == -1){
                perror("read");
                exit(EXIT_FAILURE);
            }

            printf("Pid: %d Status: %s", all_drv[i].dr_pid, res.status == 0 ? "Busy " : "Available");
            res.status == 0 ? printf("%u\n", res.timer) : printf("\n");
            return;
        }
    }
    printf("Incorrect pid\n");
}

void get_drivers(DRV *all_drv, int curr_len_drv){
    if (curr_len_drv == 0) { printf("No any drivers\n"); return; }
    for (int i = 0; i < curr_len_drv; i++) { get_status(all_drv[i].dr_pid, all_drv, curr_len_drv); }
}

void create_driver_process(DRV *all_drv, int curr_len_drv){
    int sv[2];
    socketpair(AF_UNIX, SOCK_STREAM, 0, sv);

    pid_t pid;
    switch (pid = fork()) {
        case -1:
            perror("fork");
            exit(EXIT_FAILURE);

        case 0: {
            close(sv[0]);

            DRV new_drv;
            new_drv.status = 1;
            new_drv.timer = 0;

            int timer_fd = timerfd_create(CLOCK_MONOTONIC, 0);
            int epoll_fd = epoll_create1(0);

            struct epoll_event ev, events[2];

            ev.events = EPOLLIN; 
            ev.data.fd = sv[1];
            epoll_ctl(epoll_fd, EPOLL_CTL_ADD, sv[1], &ev);

            ev.events = EPOLLIN; 
            ev.data.fd = timer_fd;
            epoll_ctl(epoll_fd, EPOLL_CTL_ADD, timer_fd, &ev);

            while (1) {
                int nfds = epoll_wait(epoll_fd, events, 2, -1);
                for (int i = 0; i < nfds; i++) {
                    if (events[i].data.fd == sv[1]) {
                        Msg m;
                        if (read(sv[1], &m, sizeof(m)) <= 0) {
                            close(timer_fd);
                            close(epoll_fd);
                            close(sv[1]);
                            exit(EXIT_SUCCESS);
                        }

                        if (new_drv.status == 0) {
                            struct itimerspec curr;
                            timerfd_gettime(timer_fd, &curr);
                            new_drv.timer = (unsigned int)curr.it_value.tv_sec;
                        }

                        if (m.cmd == 1) {
                            if (new_drv.status == 0) { 
                                if (write(sv[1], &new_drv, sizeof(new_drv)) == -1){
                                    perror("write");
                                    exit(EXIT_FAILURE);
                                } 
                            } 
                            else {
                                new_drv.status = 0;
                                new_drv.timer = m.task_time;

                                struct itimerspec ts = {0};
                                ts.it_value.tv_sec = m.task_time;
                                timerfd_settime(timer_fd, 0, &ts, NULL);

                                DRV start_task;
                                start_task.status = 1; 
                                start_task.timer = 0;
                                if (write(sv[1], &start_task, sizeof(start_task)) == -1){
                                    perror("write");
                                    exit(EXIT_FAILURE);
                                }
                            }
                        } 
                        else if (m.cmd == 2) {
                            if (write(sv[1], &new_drv, sizeof(new_drv)) == -1){
                                perror("write");
                                exit(EXIT_FAILURE);
                            }
                        }
                    } 
                    else if (events[i].data.fd == timer_fd) {
                        unsigned long long int exp;
                        if (read(timer_fd, &exp, sizeof(exp)) == -1){
                            perror("read");
                            exit(EXIT_FAILURE);
                        }
                        new_drv.status = 1;
                        new_drv.timer = 0;
                    }
                }
            }
        }

        default: {
            close(sv[1]);
            all_drv[curr_len_drv].dr_pid = pid;
            all_drv[curr_len_drv].status = 1;
            all_drv[curr_len_drv].timer = 0;
            all_drv[curr_len_drv].sock_fd = sv[0];
            break;
        }
    }
}