#include "demo_target.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    demo_target_t target;
    double value;
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <sensor-value>\n",
                argv[0] == NULL ? "demo_target" : argv[0]);
        return 2;
    }
    value = strtod(argv[1], NULL);
    if (demo_target_init(&target, -100.0, 100.0, 0.0, 100U) != 0) {
        return 1;
    }
    if (demo_target_update(&target, value, 10U) != 0) {
        return 1;
    }
    printf("state=%d output=%.3f\n",
           (int)target.state, demo_target_output(&target));
    return target.state == DEMO_STATE_DEGRADED ? 1 : 0;
}
