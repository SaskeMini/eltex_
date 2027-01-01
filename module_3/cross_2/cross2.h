#include <sys/types.h>
#include <sys/socket.h>
#include <sys/epoll.h>
#include <sys/timerfd.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <signal.h>

#define MAX_DRV 100
#define MAX_LEN_STR 67

typedef struct drivers{
    pid_t dr_pid;
    int status;
    unsigned int timer;
    int sock_fd;
} DRV;

typedef struct {
    int cmd;
    unsigned int task_time;
} Msg;

void clear_stdin();
void get_status(pid_t pid_driver, DRV *all_drv, int curr_len_drv);
void get_drivers(DRV *all_drv, int curr_len_drv);
void create_driver_process(DRV *all_drv, int curr_len_drv);