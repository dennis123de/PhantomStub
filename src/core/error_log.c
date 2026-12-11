#include "phantomstub/error.h"
#include "phantomstub/log.h"
#include <stdarg.h>
#include <stdio.h>

static ps_log_level_t g_log_level = PS_LOG_INFO;

const char *ps_err_str(ps_err_t err) {
    switch (err) {
        case PS_OK:              return "ok";
        case PS_ERR_INVALID_ARG: return "invalid argument";
        case PS_ERR_NOMEM:       return "out of memory";
        case PS_ERR_IO:          return "i/o error";
        case PS_ERR_PARSE:       return "parse error";
        case PS_ERR_NOT_FOUND:   return "not found";
        case PS_ERR_UNSUPPORTED: return "unsupported";
        case PS_ERR_TIMEOUT:     return "timeout";
        case PS_ERR_STATE:       return "invalid state";
        case PS_ERR_SPEC_MISSING_FIELD: return "spec missing field";
        case PS_ERR_SPEC_INVALID_KIND: return "spec invalid kind";
        case PS_ERR_SPEC_INVALID_PATH: return "spec invalid path";
        case PS_ERR_SPEC_INVALID_BEHAVIOR: return "spec invalid behavior";
        default:                 return "unknown error";
    }
}

void ps_log_set_level(ps_log_level_t level) {
    g_log_level = level;
}

ps_log_level_t ps_log_get_level(void) {
    return g_log_level;
}

void ps_log_msg(ps_log_level_t level, const char *file, int line, const char *fmt, ...) {
    va_list args;
    if (level > g_log_level) {
        return;
    }
    fprintf(stderr, "[%d] %s:%d: ", (int)level, file, line);
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fputc('\n', stderr);
}
