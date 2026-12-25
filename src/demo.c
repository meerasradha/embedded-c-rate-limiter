#include "rate_limiter.h"
#include <inttypes.h>
#include <stdio.h>

int main(void)
{
    rate_limiter_t limiter;
    rate_limiter_init(&limiter);
    const uint32_t timestamps[] = {0, 0, 0, 0, 999, 1000, 1001};
    puts("time_ms,status,retry_after_ms");
    for (unsigned i = 0; i < sizeof timestamps / sizeof timestamps[0]; ++i) {
        rl_decision_t d = rate_limiter_try(&limiter, timestamps[i]);
        printf("%" PRIu32 ",%s,%" PRIu32 "\n", timestamps[i],
               d.status == RL_ALLOW ? "ALLOW" : d.status == RL_THROTTLED
               ? "THROTTLED" : "ERROR", d.retry_after_ms);
    }
    return 0;
}
