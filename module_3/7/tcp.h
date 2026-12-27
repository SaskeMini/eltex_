#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/stat.h>
#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include <signal.h>
#include <sys/select.h>
#include <poll.h>

#define PORT 8080
#define RIGHTS 0644
#define IP_ADDRESS "172.30.216.50"

int create_server_socket();
int send_all(int, const void *, int);
char* read_file(int, fd_set *, int *);