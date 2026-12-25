#include "rate_limiter.h"
#include <assert.h>
#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>

static void check(rate_limiter_t *l, uint32_t t, rl_status_t status, uint32_t retry)
{
    const rl_decision_t r = rate_limiter_try(l, t);
    assert(r.status == status);
    assert(r.retry_after_ms == retry);
}
static void fill(rate_limiter_t *l, uint32_t t)
{
    rate_limiter_init(l);
    for (unsigned i = 0; i < RL_CAPACITY; ++i) check(l, t, RL_ALLOW, 0);
}
static void test_exact_boundaries(void)
{
    rate_limiter_t l;
    fill(&l, 0);
    check(&l, 0, RL_THROTTLED, 1000);
    check(&l, 999, RL_THROTTLED, 1);
    check(&l, 1000, RL_ALLOW, 0);
    check(&l, 1001, RL_ALLOW, 0);
    puts("PASS TC-R01 | 3 grants, fourth blocked, 999 denied, 1000/1001 allowed");
}
static void test_staggered_expiry(void)
{
    rate_limiter_t l;
    rate_limiter_init(&l);
    check(&l, 0, RL_ALLOW, 0);
    check(&l, 100, RL_ALLOW, 0);
    check(&l, 200, RL_ALLOW, 0);
    check(&l, 999, RL_THROTTLED, 1);
    check(&l, 1000, RL_ALLOW, 0);
    check(&l, 1000, RL_THROTTLED, 100);
    check(&l, 1099, RL_THROTTLED, 1);
    check(&l, 1100, RL_ALLOW, 0);
    check(&l, 1200, RL_ALLOW, 0);
    puts("PASS TC-R02 | sliding expiry is per accepted request");
}
static void test_denied_requests_do_not_extend_window(void)
{
    rate_limiter_t l;
    fill(&l, 50);
    for (uint32_t t = 51; t < 1050; ++t) check(&l, t, RL_THROTTLED, 1050 - t);
    check(&l, 1050, RL_ALLOW, 0);
    puts("PASS TC-R03 | 999 rejected retries do not extend window");
}
static void test_wrap(void)
{
    rate_limiter_t l;
    const uint32_t start = UINT32_MAX - UINT32_C(499);
    fill(&l, start);
    check(&l, UINT32_MAX, RL_THROTTLED, 501);
    check(&l, 0, RL_THROTTLED, 500);
    check(&l, 499, RL_THROTTLED, 1);
    check(&l, 500, RL_ALLOW, 0);
    puts("PASS TC-R04 | UINT32_MAX rollover; age 999/1000 boundary verified");
}
static void test_backward_timestamp(void)
{
    rate_limiter_t l;
    fill(&l, 100);
    check(&l, 99, RL_TIME_ERROR, 0);
    assert(l.used == 3 && l.last_now == 100);
    check(&l, 1099, RL_THROTTLED, 1);
    check(&l, 1100, RL_ALLOW, 0);
    puts("PASS TC-R05 | backward tick rejected; state unchanged");
}
static void test_half_range(void)
{
    rate_limiter_t l;
    fill(&l, 0);
    check(&l, RL_HALF_RANGE, RL_TIME_ERROR, 0);
    assert(l.used == 3 && l.last_now == 0);
    check(&l, RL_HALF_RANGE - 1, RL_ALLOW, 0);
    puts("PASS TC-R06 | ambiguous half-range rejected; largest valid forward gap allowed");
}
static void test_init_null(void)
{
    rate_limiter_t l;
    fill(&l, 20);
    rate_limiter_init(&l);
    check(&l, 20, RL_ALLOW, 0);
    check(NULL, 20, RL_INVALID_ARGUMENT, 0);
    rate_limiter_init(NULL);
    puts("PASS TC-R07 | init resets state; null argument handled");
}
static void test_burst_after_rollover_window(void)
{
    rate_limiter_t l;
    fill(&l, 999);
    check(&l, 1000, RL_THROTTLED, 999); /* Not a fixed-window reset. */
    check(&l, 1998, RL_THROTTLED, 1);
    check(&l, 1999, RL_ALLOW, 0);
    puts("PASS TC-R08 | fixed-window burst loophole prevented");
}
static void test_reference_model(void)
{
    rate_limiter_t l;
    rate_limiter_init(&l);
    uint64_t now = (uint64_t)UINT32_MAX - 500;
    uint64_t accepted[RL_CAPACITY] = {0};
    unsigned used = 0;
    uint32_t rng = UINT32_C(0x1234ABCD);
    /* 64-bit absolute time oracle with a direct active-set calculation. */
    for (unsigned step = 0; step < 50000; ++step) {
        rng = rng * UINT32_C(1664525) + UINT32_C(1013904223);
        now += (rng >> 8) % 600;
        unsigned active = 0;
        uint64_t oldest = UINT64_MAX;
        for (unsigned i = 0; i < used; ++i) {
            if (now - accepted[i] < RL_WINDOW_MS) {
                if (accepted[i] < oldest) oldest = accepted[i];
                ++active;
            }
        }
        rl_status_t expected = active >= RL_CAPACITY ? RL_THROTTLED : RL_ALLOW;
        uint32_t retry = expected == RL_THROTTLED
                       ? (uint32_t)(oldest + RL_WINDOW_MS - now) : 0;
        check(&l, (uint32_t)now, expected, retry);
        if (expected == RL_ALLOW) {
            unsigned next = 0;
            for (unsigned i = 0; i < used; ++i)
                if (now - accepted[i] < RL_WINDOW_MS) accepted[next++] = accepted[i];
            accepted[next++] = now;
            used = next;
        }
    }
    puts("PASS TC-R09 | 50,000 deterministic events matched 64-bit reference model");
}
int main(void)
{
    test_exact_boundaries();
    test_staggered_expiry();
    test_denied_requests_do_not_extend_window();
    test_wrap();
    test_backward_timestamp();
    test_half_range();
    test_init_null();
    test_burst_after_rollover_window();
    test_reference_model();
    puts("9/9 rate-limiting test groups passed");
    return 0;
}
