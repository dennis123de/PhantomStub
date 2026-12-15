/* QNX SDP 8.0 OS wrapper stub.
 * Verified only by QNX Runner on QNX SDP 8.0.
 */
#define _POSIX_C_SOURCE 200112L
#include "phantomstub/os.h"
#include <time.h>

uint64_t ps_os_now_ns(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0U;
    }
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

ps_err_t ps_os_sleep_ms(uint32_t ms) {
    struct timespec req;
    req.tv_sec = (time_t)(ms / 1000U);
    req.tv_nsec = (long)(ms % 1000U) * 1000000L;
    if (nanosleep(&req, NULL) != 0) {
        return PS_ERR_IO;
    }
    return PS_OK;
}

ps_err_t ps_os_sleep_ns(uint64_t ns) {
    struct timespec req;
    req.tv_sec = (time_t)(ns / 1000000000ULL);
    req.tv_nsec = (long)(ns % 1000000000ULL);
    if (nanosleep(&req, NULL) != 0) {
        return PS_ERR_IO;
    }
    return PS_OK;
}
