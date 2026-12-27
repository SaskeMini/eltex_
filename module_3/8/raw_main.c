#include "raw.h"

static void flush_in(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

int main(void) {
    SnifferConfig cfg;
    memset(&cfg, 0, sizeof(cfg));

    char iface[64];
    int mode = 0;

    printf("Filter (1-Task6, 2-DNS): ");
    if (scanf("%d", &mode) != 1 || mode < 1 || mode > 2) {
        fprintf(stderr, "filter\n");
        return 1;
    }
    cfg.mode = mode;
    flush_in();

    if (cfg.mode == 1) {
        unsigned int p = 0;
        printf("Port: ");
        if (scanf("%u", &p) != 1 || p == 0 || p > 65535) {
            fprintf(stderr, "port\n");
            return 1;
        }
        cfg.port = (uint16_t)p;
        flush_in();
    }

    printf("Interface: ");
    if (!fgets(iface, sizeof(iface), stdin)) {
        fprintf(stderr, "iface\n");
        return 1;
    }
    iface[strcspn(iface, "\n")] = '\0';
    cfg.iface = iface;

    return run_sniffer(&cfg);
}