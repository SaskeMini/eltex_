#include <stdint.h>

typedef enum {
    FILTER_TASK6 = 1,
    FILTER_DNS = 2,
    FILTER_ALL = 3
} FilterMode;

typedef struct {
    FilterMode mode;
    uint16_t port;
    int limit;
    const char *iface;
} SnifferConfig;

int run_sniffer(const SnifferConfig *cfg);