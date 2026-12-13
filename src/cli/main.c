#include "phantomstub/phantomstub.h"
#include "phantomstub/cli.h"

int main(int argc, char **argv) {
    ps_cli_options_t options;
    ps_err_t err = ps_cli_parse(argc, argv, &options);
    if (err != PS_OK) {
        ps_cli_print_help((argc > 0) ? argv[0] : "phantomstub");
        return 2;
    }
    return ps_cli_run(&options);
}
