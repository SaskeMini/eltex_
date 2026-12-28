#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <signal.h>

#define MAX_PACKET_SIZE 65535
#define DST_PORT 51000
#define MAX_CLIENTS 100
#define PAYLOAD_MAX 1024

typedef struct Client {
    int sockfd;
    struct sockaddr_in srv_addr;
    struct sockaddr_in from_addr;
    socklen_t from_len;
    uint32_t srv_ip;
    uint16_t local_port;
    volatile sig_atomic_t stop; 
} Cli;


typedef struct Message {
    uint32_t src_ip;
    uint16_t src_port;
    int count;
} Mes;

typedef struct Server {
    int sockfd;
    struct sockaddr_in cliaddr;
    socklen_t client_size;
    Mes messages[MAX_CLIENTS];
    int client_count;
} Serv;