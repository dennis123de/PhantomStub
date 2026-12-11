#ifndef PHANTOMSTUB_ERROR_H
#define PHANTOMSTUB_ERROR_H

typedef enum {
    PS_OK = 0,
    PS_ERR_INVALID_ARG = -1,
    PS_ERR_NOMEM = -2,
    PS_ERR_IO = -3,
    PS_ERR_PARSE = -4,
    PS_ERR_NOT_FOUND = -5,
    PS_ERR_UNSUPPORTED = -6,
    PS_ERR_TIMEOUT = -7,
    PS_ERR_STATE = -8,
    PS_ERR_SPEC_MISSING_FIELD = -9,
    PS_ERR_SPEC_INVALID_KIND = -10,
    PS_ERR_SPEC_INVALID_PATH = -11,
    PS_ERR_SPEC_INVALID_BEHAVIOR = -12
} ps_err_t;

const char *ps_err_str(ps_err_t err);

#endif /* PHANTOMSTUB_ERROR_H */
