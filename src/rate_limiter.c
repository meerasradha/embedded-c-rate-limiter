#include "rate_limiter.h"
#include <stddef.h>

void rate_limiter_init(rate_limiter_t *limiter)
{
    if (limiter != NULL) {
        *limiter = (rate_limiter_t){0};
    }
}

rl_decision_t rate_limiter_try(rate_limiter_t *limiter, uint32_t now_ms)
{
    if (limiter == NULL || limiter->used > RL_CAPACITY) {
        return (rl_decision_t){RL_INVALID_ARGUMENT, 0};
    }

    /* RL-004: unsigned difference is valid across counter wrap;
       reject ambiguous/backward observations without mutating state. */
    if (limiter->has_time &&
        (uint32_t)(now_ms - limiter->last_now) >= RL_HALF_RANGE) {
        return (rl_decision_t){RL_TIME_ERROR, 0};
    }

    limiter->has_time = true;
    limiter->last_now = now_ms;

    /* RL-002: every accepted request aged 1000 ms or more expires.
       A fixed array, bounded work, and no dynamic allocation. */
    unsigned retained = 0;
    for (unsigned i = 0; i < limiter->used; ++i) {
        if ((uint32_t)(now_ms - limiter->accepted_at[i]) < RL_WINDOW_MS) {
            limiter->accepted_at[retained++] = limiter->accepted_at[i];
        }
    }
    limiter->used = retained;

    /* RL-001/RL-003: at most three grants in (now-1000, now].
       Denied requests do not append or extend the window. */
    if (limiter->used == RL_CAPACITY) {
        const uint32_t age = (uint32_t)(now_ms - limiter->accepted_at[0]);
        return (rl_decision_t){RL_THROTTLED, RL_WINDOW_MS - age};
    }

    limiter->accepted_at[limiter->used++] = now_ms;
    return (rl_decision_t){RL_ALLOW, 0};
}
