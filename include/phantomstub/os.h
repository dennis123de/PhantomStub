#ifndef PHANTOMSTUB_OS_H
#define PHANTOMSTUB_OS_H

#include <stdint.h>
#include "phantomstub/error.h"

uint64_t ps_os_now_ns(void);
ps_err_t ps_os_sleep_ms(uint32_t ms);

#endif /* PHANTOMSTUB_OS_H */
