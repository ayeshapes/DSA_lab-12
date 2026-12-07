# Task 4 - Trace a successful plan

Traces are produced by `tests/task4_traces.cpp` (full output in `task4_traces.txt`).
All results below match the predictions made before running.

## Successful plan (Engineer B2, Wait, Wait, A2 | Scout B4 | Runner B3, C3, D3, E3)

| Tick | Engineer | Scout and cart | Runner |
|---|---|---|---|
| 1 | Opens gate at B2 | Switch freezes cart at E4 | Moves to B3 |
| 2 | Waits at B2 | Cart stays at E4 | Enters gate at C3 |
| 3 | Waits at B2 | Cart stays at E4 | Collects core at D3 |
| 4 | Returns to A2 | Cart stays parked | Delivers at E3 |

Result: **Delivered at tick 4**. Matches the manual's expected trace.

## Repair the plan

Remove both Engineer waits (Engineer: B2, A2).

- Prediction: the first blocked tick is **tick 2**, and **C3** stays at the front of the Runner's queue.
- Observed: tick 2, `Runner at B3: C3 blocked by closed gate (Move retained) [next: C3]`.
  The Runner never gets past B3, so the run ends **Failed at tick 12**.

Fewest Engineer waits that restore success: **1** (Engineer: B2, Wait, A2).

| Waits | Result |
|---|---|
| 0 | Failed at tick 12 |
| 1 | Delivered at tick 4 |

Why a shorter plan fails: the Engineer acts before the Runner each tick, and the gate is open only while the
Engineer stands on the plate. The Runner is at B3 after tick 1 and tries to enter the gate on tick 2. With no
wait, the Engineer leaves the plate on tick 2 *before* the Runner moves, so the gate is closed and C3 is blocked.
One wait keeps the Engineer on the plate through tick 2, so the Runner enters C3. On tick 3 the Engineer leaves
and the gate closes, but a robot already inside a closed gate may leave, so the Runner steps on to D3 and wins on tick 4.

## Additional checks (each from the original successful plan)

| Change | Expected | Observed |
|---|---|---|
| Clear the Scout plan | Cart blocks E3 on tick 4, Runner retries and wins on tick 5 | Tick 4: `E3 blocked: occupied by cart`; Delivered at tick 5 |
| Delay the Scout by one tick | Switch freezes cart on E3, no delivery by the deadline | Cart frozen on E3; Failed at tick 12 |
| Append waypoint C2 | Wall rejected, existing commands intact | Rejected; Runner plan still 4 commands |
| Reset and repeat | Same events and outcome | Traces identical; Delivered at tick 4 |
