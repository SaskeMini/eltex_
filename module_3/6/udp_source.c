#include "udp.h"

int is_my_ip(struct in_addr sender_ip) {
    struct ifaddrs *ifaddr, *ifa;
    if (getifaddrs(&ifaddr) == -1) {
        return 0;
    }

    int match = 0;
    for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
        if (ifa->ifa_addr == NULL) continue;
        if (ifa->ifa_addr->sa_family == AF_INET) {
            struct sockaddr_in *sa = (struct sockaddr_in *)ifa->ifa_addr;
            if (sa->sin_addr.s_addr == sender_ip.s_addr) {
                match = 1;
                break;
            }
        }
    }

    freeifaddrs(ifaddr);
    return match;
}