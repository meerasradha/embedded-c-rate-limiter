# Sliding-window embedded C rate limiter

A standalone C11 example for limiting diagnostic or event requests in firmware. No platform dependencies, heap allocation, wall-clock dependency or blocking delay in the core.

## Requirement

Accept at most three requests in any rolling 1000-ms interval (now - 1000, now], measured on a trusted millisecond tick. A grant exactly 1000 ms old expires. Rejections must not count as grants or restart the window. Use a fixed-size state array. Not tied to any production diagnostic standard.

| ID | Acceptance criterion |
|---|---|
| RL-001 | First three eligible requests accepted; fourth within same rolling window denied. |
| RL-002 | Exactly 999 ms old is retained; at 1000 ms old it expires; staggered grants expire independently. |
| RL-003 | A throttled request reports milliseconds until earliest grant expires; denied requests never append timestamps. |
| RL-004 | Monotonic uint32_t millisecond counter rollover handled with unsigned subtraction; ambiguous/backward input (delta >= 2^31) returns time error without mutating state. |
| RL-005 | Initialization clears state; null limiter handled safely; fixed storage, no allocation. |

## Interface and algorithm

Caller initializes rate_limiter_t once, then invokes rate_limiter_try(&limiter, now_ms) from a serialized task or protected critical section. A fixed array stores the last active accepted timestamps. Expire old grants using unsigned elapsed time, then permit a new request when the retained count is below three. Return RL_THROTTLED with retry_after_ms otherwise.

```c
uint32_t age = (uint32_t)(now_ms - accepted_at);
if (age < 1000U) {
    /* Still part of the rolling window. */
}
```

At exactly 1000 ms, the grant is no longer active. The tick must advance modulo 2^32, with less than 2^31 ms between consecutive valid calls. Time gaps of at least ~24.86 days or clock resets require explicit recovery under a trusted policy; a full wrap without observations is inherently ambiguous. Calling init can reset quotas and must not be exposed to untrusted requests. The module is not reentrant; serialize externally, including initialization, and take a coherent tick snapshot. Millisecond quantization limits physical timing accuracy.

## Build and test

```sh
make test
make demo
```

No additional libraries or hardware required for host tests. Assertions must not be disabled.

## Results

9/9 named test groups passed, including 50,000 deterministic host-tested events compared against a distinct 64-bit absolute-timestamp reference model. Tested exact boundary behavior, retry delay, simultaneous requests, staggered intervals, uint32 rollover, backward ticks and ambiguous half-range. UBSan run passed. An intentional off-by-one mutation in a temporary copy was detected by the existing test suite. See evidence/ and VERIFICATION.md.

## Timing diagnosis

See TIMING_DIAGNOSIS.md for a target debug methodology, instrumentation fields, reproducible negative-control test, rollover checks, scheduler and clock analysis. No physical timer or actual MCU was tested in this environment.
