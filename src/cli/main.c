#include "phantomstub/phantomstub.h"
#include <stdio.h>
#include <string.h>

static void print_usage(const char *prog) {
    printf("Usage: %s [--version] <validate|run|list-faults|report>\n", prog);
}

int main(int argc, char **argv) {
    if (argc >= 2 && strcmp(argv[1], "--version") == 0) {
        printf("phantomstub %s\n", PHANTOMSTUB_VERSION);
        return 0;
    }
    print_usage((argc > 0 && argv[0] != NULL) ? argv[0] : "phantomstub");
    return 0;
}
