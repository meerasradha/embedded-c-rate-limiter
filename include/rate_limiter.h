#ifndef RATE_LIMITER_H
#define RATE_LIMITER_H
#include <stdbool.h>
#include <stdint.h>

#define RL_CAPACITY 3U
#define RL_WINDOW_MS UINT32_C(1000)
#define RL_HALF_RANGE UINT32_C(0x80000000)

typedef enum { RL_ALLOW = 0, RL_THROTTLED, RL_TIME_ERROR, RL_INVALID_ARGUMENT } rl_status_t;
typedef struct {
    rl_status_t status;
    uint32_t retry_after_ms; /* Nonzero only for RL_THROTTLED. */
} rl_decision_t;

typedef struct {
    uint32_t accepted_at[RL_CAPACITY];
    uint32_t last_now;
    unsigned used;
    bool has_time;
} rate_limiter_t;

/* All calls must be serialized by caller. Initialize exactly once before use.
   Trusted monotonic uint32_t ms tick; consecutive calls < 2^31 ms apart. */
void rate_limiter_init(rate_limiter_t *limiter);
rl_decision_t rate_limiter_try(rate_limiter_t *limiter, uint32_t now_ms);
#endif
