#ifndef PHANTOMSTUB_CLI_H
#define PHANTOMSTUB_CLI_H

#include <stdint.h>
#include "phantomstub/error.h"

typedef enum {
    PS_CLI_HELP = 0,
    PS_CLI_VERSION,
    PS_CLI_VALIDATE,
    PS_CLI_RUN,
    PS_CLI_LIST_FAULTS,
    PS_CLI_REPORT
} ps_cli_command_t;

typedef struct {
    ps_cli_command_t command;
    const char *path;
    const char *output;
    uint64_t seed;
    int seed_set;
    int ci;
} ps_cli_options_t;

ps_err_t ps_cli_parse(int argc, char **argv, ps_cli_options_t *options);
int ps_cli_run(const ps_cli_options_t *options);
void ps_cli_print_help(const char *program);

#endif /* PHANTOMSTUB_CLI_H */
