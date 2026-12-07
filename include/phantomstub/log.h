#ifndef PHANTOMSTUB_LOG_H
#define PHANTOMSTUB_LOG_H

typedef enum {
    PS_LOG_ERROR = 0,
    PS_LOG_WARN  = 1,
    PS_LOG_INFO  = 2,
    PS_LOG_DEBUG = 3
} ps_log_level_t;

void ps_log_set_level(ps_log_level_t level);
ps_log_level_t ps_log_get_level(void);
void ps_log_msg(ps_log_level_t level, const char *file, int line, const char *fmt, ...);

#define PS_LOG_E(...) ps_log_msg(PS_LOG_ERROR, __FILE__, __LINE__, __VA_ARGS__)
#define PS_LOG_W(...) ps_log_msg(PS_LOG_WARN,  __FILE__, __LINE__, __VA_ARGS__)
#define PS_LOG_I(...) ps_log_msg(PS_LOG_INFO,  __FILE__, __LINE__, __VA_ARGS__)
#define PS_LOG_D(...) ps_log_msg(PS_LOG_DEBUG, __FILE__, __LINE__, __VA_ARGS__)

#endif /* PHANTOMSTUB_LOG_H */
