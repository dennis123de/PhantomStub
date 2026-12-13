#include "phantomstub/os.h"

static uint64_t g_mock_now_ns = 0U;

uint64_t ps_os_now_ns(void) {
    return g_mock_now_ns;
}

ps_err_t ps_os_sleep_ms(uint32_t ms) {
    g_mock_now_ns += (uint64_t)ms * 1000000ULL;
    return PS_OK;
}

ps_err_t ps_os_sleep_ns(uint64_t ns) {
    g_mock_now_ns += ns;
    return PS_OK;
}

void ps_os_mock_set_now_ns(uint64_t ns) {
    g_mock_now_ns = ns;
}
