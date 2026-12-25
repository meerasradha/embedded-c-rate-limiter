# Requirements and verification evidence

| ID | Implementation | Test cases |
|---|---|---|
| RL-001 | Capacity check and append in rate_limiter_try | TC-R01, R02, R08, R09 |
| RL-002 | age-based expiration in rate_limiter_try | TC-R01, R02, R04, R08, R09 |
| RL-003 | Throttle return and retry calculation | TC-R01, R02, R03, R09 |
| RL-004 | unsigned differences / half-range check | TC-R04, R05, R06, R09 |
| RL-005 | init/null check, fixed struct and array | TC-R07 (functional); code inspection (storage) |

## Executed test groups

| Test | Expected / measured test result |
|---|---|
| TC-R01 | 3 grants; fourth same tick blocked; 999 denied; 1000/1001 allowed — PASS |
| TC-R02 | Staggered grants expire separately — PASS |
| TC-R03 | 999 rejected retry requests do not shift earliest expiry — PASS |
| TC-R04 | Counter wraps from UINT32_MAX to zero; age 999 denied; 1000 permitted — PASS |
| TC-R05 | Backward time rejected with state unchanged — PASS |
| TC-R06 | Delta of exactly 2^31 rejected; delta of 2^31−1 accepted — PASS |
| TC-R07 | Reset and null argument handled — PASS |
| TC-R08 | Burst across a fixed-window boundary still denied — PASS |
| TC-R09 | 50,000 decisions/retry times matched independent 64-bit reference model — PASS |

Evidence: evidence/test_results.txt, evidence/boundary_trace.csv, evidence/ubsan.txt and evidence/negative_control.txt. Test groups overlap requirements. The tests are host-based; do not claim target execution-time measurements.

## Boundary trace

Following three grants at t = 0 ms:

| Time (ms) | Expected | Observed | Retry (ms) |
|---:|---|---|---:|
| 0, fourth | THROTTLED | THROTTLED | 1000 |
| 999 | THROTTLED | THROTTLED | 1 |
| 1000 | ALLOW | ALLOW | 0 |
| 1001 | ALLOW | ALLOW | 0 |

Exact emitted CSV is in evidence/boundary_trace.csv.
