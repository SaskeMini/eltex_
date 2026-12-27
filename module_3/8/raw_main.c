#include "sniffer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void flush_in(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

int main(void) {
    SnifferConfig cfg;
    memset(&cfg, 0, sizeof(cfg));

    char iface[64];
    int mode = 0;

    printf("Filter (1-Task6, 2-DNS, 3-All): ");
    if (scanf("%d", &mode) != 1 || mode < 1 || mode > 3) {
        fprintf(stderr, "filter\n");
        return 1;
    }
    cfg.mode = (FilterMode)mode;
    flush_in();

    if (cfg.mode == FILTER_TASK6) {
        unsigned int p = 0;
        printf("Port: ");
        if (scanf("%u", &p) != 1 || p == 0 || p > 65535) {
            fprintf(stderr, "port\n");
            return 1;
        }
        cfg.port = (uint16_t)p;
        flush_in();
    }

    printf("Interface (empty=all): ");
    if (!fgets(iface, sizeof(iface), stdin)) {
        fprintf(stderr, "iface\n");
        return 1;
    }
    iface[strcspn(iface, "\n")] = '\0';
    cfg.iface = iface;

    printf("Limit (0=inf): ");
    if (scanf("%d", &cfg.limit) != 1 || cfg.limit < 0) {
        fprintf(stderr, "limit\n");
        return 1;
    }
    flush_in();

    return run_sniffer(&cfg);
}
