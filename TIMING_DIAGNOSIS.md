# Diagnosing timing errors on an embedded target

## Example failure

A fourth request is rejected correctly at 999 ms, but remains rejected at the exact 1000 ms boundary. The requirement defines (now - 1000, now], so a grant aged 1000 ms must expire.

1. Reproduce with a fake monotonic tick: 0, 0, 0, 0, 999, 1000, 1001 ms. Do not use real-time sleeps in unit tests.
2. Record per-call raw now_ms, previous tick, unsigned age, oldest retained grant, count before/after expiration, decision, and retry_after.
3. Compare the observed trace with the 64-bit reference oracle and exact expected decisions.
4. Inspect the expiration inequality. If retention incorrectly uses age <= 1000, a grant remains active at exactly 1000 and returns THROTTLED with retry zero. Correct retention is age < 1000 (expire age >= 1000).
5. Run the original boundary tests, rollover test, randomized oracle and the target retest.

The temporary mutant using <= was actually built and caught by the host tests; see evidence/negative_control.txt.

## Timing error diagnosis matrix

| Symptom | Likely hypothesis | Evidence / retest |
|---|---|---|
| One-tick late recovery | Off-by-one compare, tick quantization | Fake ticks 999/1000/1001; inspect age |
| Blocks around UINT32_MAX | Incorrect signed arithmetic or direct deadline comparison | Cross rollover, log raw tick and unsigned elapsed |
| Throttles 10x or 1000x too early/late | Clock frequency or units mismatch | Confirm timer prescaler, OS tick rate and ms conversion against reference |
| Intermittent over-grants | Race between task and ISR, torn timer read | Stress concurrency; serialize gate and read timer atomically |
| Log appears late but decision is correct | Scheduling latency, interrupts, UART buffering | Time-stamp arrival, limiter entry/exit, and response separately; use lightweight ring buffer or hardware trace |
| Behavior changes after sleep/reset | Tick stopped, reset, or counter discontinuity | Verify timer behavior across power states; controlled reset policy, no untrusted quota reset |
| Deadline missed even with expected logic | Execution jitter or slow instrumentation | GPIO edge on entry/exit, compare against logic analyzer; measure worst-case under representative load |

Use independent references: a debugger such as TRACE32, a hardware timer/GPIO trace or an RTOS trace. Prefer *non-halting* observation for timing measurements; breakpoints can alter timing.

## Target retest (proposed, not executed)

- Run identical fake-tick vector and hardware boundary stimulus at 999/1000/1001 ms.
- Measure timestamp accuracy against a logic analyzer or separately calibrated timer.
- Repeat under nominal and interrupt-heavy load; log observed min/max recovery time and accepted-request counts.
- Verify rollover and backward/ambiguous tick handling using injected tick values, not waiting 49 days.
- Test simultaneous task/interrupt requests using the chosen serialization mechanism.
- Compare against the rolling-window invariant: no more than three grants per 1000 ms half-open window.
- Report actual measured results; do not treat host simulated tick times as physical latency.
