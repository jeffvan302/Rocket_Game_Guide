# Orbit iteration 2 · Faster demonstrations and model testing

**Proposal for review** · Instruction 019 · Documentation only

A presenter may want to watch one descent quickly or find out how often a controller lands. These need different clocks. At 300% a 30-second recording still takes 10 seconds. A test can finish many flights while one example plays.

**Recommendation** — Prioritize continuous Test for measuring performance. Offer 100–300% playback as a separate option for demonstrations. The [requirements](03-requirements.md#iteration-2-testing-options) extend the original scope. Neither change is implemented here.

## Stage 04 · Proposed workflow

1. Pause training at the normal generation boundary or open a saved session. Choose **Current** or **Best**. Disable Best with an explanation if no eligible winner exists.
2. Select **Test** in the training controls. Reuse the Gravity test list, defaulting to the active gravity or pool. Validate it before starting. For example, choose `6.8, 8, 9.5`. Show the selected model, source generation and levels before the first flight.
3. Run continuously until **Stop test**. Show completed flights, landings, landing rate, peak score, mean score and flights per second. Keep training history visible and clearly distinguish the test results. Show the latest paths and optionally replay a sampled flight with its flight ID and gravity.
4. Stop to retain the summary on screen. Discard unfinished flights. Restore **Resume training** without starting it. Changing model or levels starts a fresh test with fresh counters. Preserve the existing one-shot **Test gravity levels** comparison.

**Control choice for review** — A Train/Test selector can reuse the Resume button space. Default to Train. In Test mode the action reads **Start test**, then **Stop test**. A dedicated adjacent button is an alternative if the panel has room.

## How to compare gravity levels

Freeze the selected controller and its matching input normalization once. Use deterministic actions without exploration. For each new starting scenario, run one flight per gravity with the same initial conditions and wind sequence. Change only gravity. Advance to a fresh scenario each round. Use a repeatable seed sequence so a second run with another controller can face the same starts. Keep this list independent of the training pool.

Report each gravity separately and include a total. For each row, count every completed outcome, including crashes, offscreen losses and timeouts. Landing rate is landings divided by completed flights. Peak is the highest final score, even if all scores are negative. Mean is the sum of final scores divided by completed flights. Compute totals from individual flights. Show a dash before the first result. Mark a partially completed round so readers can compare equal sample sizes.

## Changes to assess

| Area | Existing behavior and proposed change |
| --- | --- |
| Controls · `ui/Main.qml` | Extend Current/Best and gravity controls. Prevent simultaneous training, testing, model replacement and conflicting physics changes. Keep Stop responsive. |
| Timing · `src/desk.h`, `src/scope.cpp` | Recorded replay uses `replayClock`. Live viewing advances in fixed steps using `fraction`. Scale elapsed viewing time only, preserving the physics step, action cadence and independent sky animation. |
| Evaluation · `main.cpp`, `src/desk.h` | The existing `gravity-check` worker returns a final report for 64 matched starts per level. Assess extracting its scenario generation and scoring for a long-lived worker. Send periodic summaries and a bounded sample of paths. Preserve the existing command and final report format. |
| Session isolation | Use a read-only snapshot and separate random state. Never update weights, normalization statistics, optimizer, training history, generation, Best selection or saved session. Ignore late messages after stop or worker failure. |

## Stage 05 · Review and acceptance checks

| Risk | Evidence needed before release |
| --- | --- |
| Playback changes the result | Replay the same recorded flight at 100%, 200% and 300%. Check identical trajectory, outcome and score, roughly half and one-third elapsed time, and no jump when speed changes midflight. |
| Testing accidentally trains | Compare session state before and after a long test. Resume and compare the next seeded generation with a control run that skipped testing. |
| One gravity dominates | Run 64 matched rounds at three levels. Expect 64 results per level and 192 total. Compare the selected controller with the existing gravity report using matching starts and scoring. Verify changing the order of levels preserves per-level results. |
| Misleading totals | Feed two landed flights scoring 10 and 20 and one crash scoring −6. Expect 2/3 landed, peak 20 and mean 8. Verify negative-only scores, zero flights and cancellation mid-round. |
| Display slows evaluation | Measure completed flights per second on the target Windows CPU with paths on and off for Dense and Gravity CNN. Check sustained memory use, resizing, stopping and repeated restarts. A slow display may skip drawings, never scored outcomes. |

**Decisions still open** — Choose Test alone or both features, confirm whether speed also affects live viewing, and agree on a measured throughput target. Several completed flights per second is the goal. Existing training speed alone cannot establish it. No implementation or benchmark is part of this iteration request.
