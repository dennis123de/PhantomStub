#ifndef PHANTOMSTUB_OS_H
#define PHANTOMSTUB_OS_H

#include <stdint.h>
#include "phantomstub/error.h"

uint64_t ps_os_now_ns(void);
ps_err_t ps_os_sleep_ms(uint32_t ms);
ps_err_t ps_os_sleep_ns(uint64_t ns);

#ifdef PHANTOMSTUB_HOST
void ps_os_mock_set_now_ns(uint64_t ns);
#endif

#endif /* PHANTOMSTUB_OS_H */
