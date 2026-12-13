#include "phantomstub/cli.h"
#include "phantomstub/phantomstub.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void ps_cli_print_help(const char *program) {
    const char *name = (program != NULL && program[0] != '\0')
                           ? program
                           : "phantomstub";
    printf("Usage:\n");
    printf("  %s --help\n", name);
    printf("  %s --version\n", name);
    printf("  %s validate <spec|scenario>\n", name);
    printf("  %s run <scenario> [--seed N] [--output FILE] [--ci]\n", name);
    printf("  %s list-faults\n", name);
    printf("  %s report <trace>\n", name);
}

ps_err_t ps_cli_parse(int argc, char **argv, ps_cli_options_t *options) {
    int i;
    if (options == NULL || (argc > 0 && argv == NULL)) {
        return PS_ERR_INVALID_ARG;
    }
    options->command = PS_CLI_HELP;
    options->path = NULL;
    options->output = NULL;
    options->seed = 0U;
    options->seed_set = 0;
    options->ci = 0;
    if (argc < 2) {
        return PS_OK;
    }
    if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        options->command = PS_CLI_HELP;
    } else if (strcmp(argv[1], "--version") == 0) {
        options->command = PS_CLI_VERSION;
    } else if (strcmp(argv[1], "validate") == 0) {
        options->command = PS_CLI_VALIDATE;
        if (argc < 3) {
            return PS_ERR_INVALID_ARG;
        }
        options->path = argv[2];
    } else if (strcmp(argv[1], "run") == 0) {
        options->command = PS_CLI_RUN;
        if (argc < 3) {
            return PS_ERR_INVALID_ARG;
        }
        options->path = argv[2];
    } else if (strcmp(argv[1], "list-faults") == 0) {
        options->command = PS_CLI_LIST_FAULTS;
    } else if (strcmp(argv[1], "report") == 0) {
        options->command = PS_CLI_REPORT;
        if (argc < 3) {
            return PS_ERR_INVALID_ARG;
        }
        options->path = argv[2];
    } else {
        return PS_ERR_INVALID_ARG;
    }
    for (i = 3; i < argc; i++) {
        if (strcmp(argv[i], "--seed") == 0) {
            char *end;
            unsigned long long value;
            if (i + 1 >= argc) {
                return PS_ERR_INVALID_ARG;
            }
            errno = 0;
            value = strtoull(argv[++i], &end, 10);
            if (errno != 0 || end == argv[i] || *end != '\0') {
                return PS_ERR_INVALID_ARG;
            }
            options->seed = (uint64_t)value;
            options->seed_set = 1;
        } else if (strcmp(argv[i], "--output") == 0) {
            if (i + 1 >= argc) {
                return PS_ERR_INVALID_ARG;
            }
            options->output = argv[++i];
        } else if (strcmp(argv[i], "--ci") == 0) {
            options->ci = 1;
        } else if (strcmp(argv[i], "--help") == 0 ||
                   strcmp(argv[i], "-h") == 0) {
            options->command = PS_CLI_HELP;
        } else if (strcmp(argv[i], "--version") == 0) {
            options->command = PS_CLI_VERSION;
        } else {
            return PS_ERR_INVALID_ARG;
        }
    }
    return PS_OK;
}

static int validate_path(const char *path) {
    ps_device_spec_t spec;
    ps_scenario_t scenario;
    ps_err_t spec_err = ps_spec_load(path, &spec);
    if (spec_err == PS_OK) {
        ps_spec_free(&spec);
        return 0;
    }
    ps_spec_free(&spec);
    (void)spec_err;
    if (ps_scenario_load(path, &scenario) == PS_OK) {
        ps_scenario_free(&scenario);
        return 0;
    }
    ps_scenario_free(&scenario);
    return 1;
}

int ps_cli_run(const ps_cli_options_t *options) {
    if (options == NULL) {
        return 2;
    }
    switch (options->command) {
        case PS_CLI_HELP:
            ps_cli_print_help("phantomstub");
            return 0;
        case PS_CLI_VERSION:
            printf("phantomstub %s\n", PHANTOMSTUB_VERSION);
            return 0;
        case PS_CLI_VALIDATE:
            if (options->path == NULL) {
                return 2;
            }
            return validate_path(options->path) == 0 ? 0 : 1;
        case PS_CLI_RUN: {
            ps_scenario_t scenario;
            ps_err_t err;
            if (options->path == NULL) {
                return 2;
            }
            err = ps_scenario_load(options->path, &scenario);
            if (err != PS_OK) {
                return 1;
            }
            if (options->seed_set) {
                scenario.seed = options->seed;
            }
            ps_trace_reset();
            if (options->ci) {
                ps_scenario_free(&scenario);
                {
                    const char *paths[1];
                    size_t passed = 0U;
                    size_t failed = 0U;
                    ps_err_t suite_err;
                    paths[0] = options->path;
                    suite_err = ps_scenario_suite_run(
                        paths, 1U, options->output, &passed, &failed);
                    printf("Scenario suite: passed=%llu failed=%llu status=%s\n",
                           (unsigned long long)passed,
                           (unsigned long long)failed,
                           suite_err == PS_OK ? "pass" : "fail");
                    return suite_err == PS_OK ? 0 : 1;
                }
            }
            err = ps_scenario_run(&scenario);
            ps_scenario_free(&scenario);
            if (err != PS_OK) {
                return 1;
            }
            if (options->output != NULL) {
                FILE *output = fopen(options->output, "wb");
                if (output == NULL) {
                    return 3;
                }
                if (ps_trace_size() != 0U) {
                    ps_trace_event_t events[4096];
                    size_t count = 0U;
                    if (ps_trace_copy(events, 4096U, &count) == PS_OK) {
                        (void)fwrite(events, sizeof(events[0]), count, output);
                    }
                }
                fclose(output);
            }
            return 0;
        }
        case PS_CLI_LIST_FAULTS: {
            static const ps_fault_kind_t kinds[] = {
                PS_FAULT_DELAY, PS_FAULT_NEVER_REPLY,
                PS_FAULT_ERROR_CODE, PS_FAULT_PARTIAL_READ,
                PS_FAULT_STUCK_VALUE, PS_FAULT_OUT_OF_RANGE,
                PS_FAULT_CORRUPT_VALUE, PS_FAULT_DISAPPEAR,
                PS_FAULT_REAPPEAR, PS_FAULT_PULSE_DROP,
                PS_FAULT_EVENT_DROP
            };
            size_t i;
            for (i = 0U; i < sizeof(kinds) / sizeof(kinds[0]); i++) {
                printf("%s\n", ps_fault_kind_name(kinds[i]));
            }
            return 0;
        }
        case PS_CLI_REPORT:
            if (options->path == NULL) {
                return 2;
            }
            {
                FILE *trace = fopen(options->path, "rb");
                if (trace == NULL) {
                    return 3;
                }
                fclose(trace);
                printf("Trace: %s\n", options->path);
                if (options->output != NULL) {
                    ps_report_t report;
                    if (ps_report_init(&report) != PS_OK ||
                        ps_report_generate(&report, 0U, "", options->path,
                                           NULL, 0U) != PS_OK) {
                        return 1;
                    }
                    if (strstr(options->output, ".json") != NULL) {
                        if (ps_report_write_json(&report,
                                                 options->output) != PS_OK) {
                            return 1;
                        }
                    } else if (ps_report_write_text(&report,
                                                    options->output) != PS_OK) {
                        return 1;
                    }
                }
            }
            return 0;
    }
    return 2;
}
