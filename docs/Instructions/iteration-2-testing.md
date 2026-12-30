# Orbit iteration 2 · Faster demonstrations and model testing

**Instruction 019 · Stages 03–05 only.** This proposal adds to the [original requirements](03-requirements.md). No controls have been added and no performance results are claimed.

A presenter may want to watch one descent quickly or find out how often a controller lands. These need different clocks. At 300% a 30-second recording still takes 10 seconds. A test can finish many flights while one example plays.

**Recommendation.** Prioritize continuous Test if only one option is selected. It answers the question “How often does this model land?” A separate speed control helps a presenter follow a particular descent. Both can coexist without changing training.

| What the learner wants | Proposed action | What advances |
| --- | --- | --- |
| Finish watching this descent sooner | Choose 100%, 150%, 200%, 250% or 300% | Viewing time. Default to 100%. |
| See many new attempts by one model | Choose Current or Best and start Test | Completed test flights and test statistics |
| Compare both controllers on a fixed sample | Keep the existing **Test gravity levels** button | One report on 64 matched starts per level |
| Improve the controller | Keep **Start training** and **Resume training** | Training generations, weights and learning history |

## Stage 04 · Proposed workflow

1. **Choose a controller.** Open a saved session or pause at a generation boundary. Show Current with its update count or Best with its winning generation. If there is no winner for this task, explain why Best is unavailable. Test the applied session only. Identify any unapplied edits before starting.
2. **Choose Test.** A Train/Test selector could reuse the main button space. Default to Train. In Test mode show **Start test**, then **Stop test**. Show the gravity list before starting. Reuse the Physics test field and its validation. Preserve an edited test list and keep it independent of the training pool.
3. **Watch and measure.** Freeze the chosen controller. Run new flights continuously until stopped. Use History, Replay, Both or Off for the view. Label test replays with the flight ID and gravity. A replay or highlight never counts as an additional flight.
4. **Read the results.** Show completed flights, landings, landing rate, peak score, mean score and completed flights per second since Start test. Offer a clearly labeled **Test results** chart alongside the existing **Learning curve** view. Plot cumulative landing rate, peak and mean after each complete round. Keep only the latest 300 points on the chart while retaining totals for the entire test. Keep training generations and results intact.
5. **Stop and compare.** Stop accepting new work, discard unfinished flights and keep the final summary visible. Identify the controller and levels that produced it. Switching model or levels requires stopping first. Only an explicit start resets the counters. Returning to Train restores the appropriate training button and never starts training automatically.

## How to compare gravity levels

Freeze the selected controller and its matching input normalization once. Use deterministic actions without exploration. For each new starting scenario, run one flight per gravity with the same initial position, velocity, tilt, fuel and wind settings. Change only gravity. Wind depends on position in [the simulator](../../src/flight.h), so different trajectories can experience different forces. Advance to a fresh scenario each round. Use the same seed and first 64 starts as the existing gravity check. Continue the random sequence beyond round 64 so the model faces new starts. Propose 1–12 distinct levels within the existing range of 0.01–200. Flag duplicate levels before launch to avoid weighting them twice.

Report each gravity separately and include a total. For each row, count every completed outcome, including crashes, offscreen losses and timeouts. Landing rate is landings divided by completed flights. Peak is the highest final score, even if all scores are negative. Mean is the sum of final scores divided by completed flights. Compute totals from individual flights. Show a dash before the first result. Mark a partially completed round so readers can compare equal sample sizes.

**Example.** Select Best and enter `6.8, 8, 9.5`. After 64 complete rounds the table should have 64 outcomes at each gravity and 192 overall. If you stop after two more flights, the summary counts 194, flags the incomplete round and shows the actual denominators. The chart ends at round 64 so each point compares equal samples. The 15 most recent paths are only a viewing window.

## Delivery sequence

Each phase has an exit check. The playback work can proceed independently if only I2-01 is selected.

| Phase | Planned work | Evidence before continuing |
| --- | --- | --- |
| A · Frozen evaluation | Reuse the [flight evaluator](../../src/trainer.h) in a test worker. Run the selected model with its own input statistics and a separate random stream. | Current and Best each match the fixed gravity report for the first 64 rounds. The next training update matches a run that skipped Test. |
| B · Continuous results | Add start, stop, per-level counters, bounded flight history and the test chart. | Results stay correct with a slow renderer, mid-round stop and restart. Training history is unchanged. |
| C · Viewing speed | Apply a viewing multiplier to recorded playback. Assess the same control for Watch model. | A speed change preserves the current flight and position. It leaves test and training outcomes unchanged. |
| D · Assessment | Exercise the selected features together on Windows 11 x64 with Dense and Gravity CNN. | Record throughput, responsiveness, memory and any unresolved limitations against the checks below. |

## Changes to assess

| Area | Existing behavior and proposed change |
| --- | --- |
| Controls · `ui/Main.qml` | Extend Current/Best and gravity controls. Prevent simultaneous training, testing, model replacement and conflicting physics changes. Keep Stop responsive. |
| Timing · `src/desk.h`, `src/scope.cpp` | Recorded replay uses `replayClock`. Live viewing advances in fixed steps using `fraction`. Scale elapsed viewing time only, preserving the physics step, action cadence and independent sky animation. |
| Evaluation · `main.cpp`, `src/desk.h` | The existing `gravity-check` worker returns a final report for 64 matched starts per level. Assess extracting its scenario generation and scoring for a long-lived worker. Send periodic summaries and a bounded sample of paths. Preserve the existing command and final report format. |
| Session isolation | Use a read-only snapshot and separate random state. Never update weights, normalization statistics, optimizer, training history, generation, Best selection or saved session. Ignore late messages after stop or worker failure. |

## Critical review at Stage 05

- **A training loop with updates disabled can still change the session.** [Trainer::generation](../../src/trainer.h) samples exploratory actions, collects input statistics and ranks winners. Keep Test on the evaluation path. Never silently substitute Current for a missing Best.
- **An animation frame can be dropped. A result cannot.** The [display channel](../../src/channel.h) can skip a busy frame. Accumulate results in the worker, publish cumulative totals with a run ID and require a final summary on stop. If the worker fails, label the last confirmed totals incomplete. Reject old messages after restart.
- **A speed control could restart the very flight being demonstrated.** [Desk::view](../../src/desk.h) clears the current replay. Change speed independently. A viewer watching a new descent uses a different clock from someone replaying a recorded path. Supporting both requires testing both clocks.
- **A flat test curve does not mean training has stalled.** The model is fixed. Label the chart by test rounds and explain that cumulative results estimate performance. Never append them to the [training chart](../../src/scope.cpp) or promote a test score to Best.

## Acceptance checks

| Risk | Evidence needed before release |
| --- | --- |
| I2-01 · Playback changes the result | Replay the same recorded flight at 100%, 200% and 300%. Check identical trajectory, outcome and score, roughly half and one-third elapsed time, and no jump when speed changes midflight. Repeat with a seeded live descent if Watch model is included. |
| I2-02 · Wrong controller | Run a session where Current and Best differ. Verify each against its own fixed report. Test unavailable Best, unapplied edits and switching selection after Stop. |
| I2-02, I2-05 · Testing accidentally trains | Compare session state before and after a long test. Resume and compare the next seeded generation with a control run that skipped testing. |
| I2-04 · One gravity dominates | Run 64 matched rounds at three levels. Expect 64 results per level and 192 total. Compare the selected controller with the existing gravity report using matching starts and scoring. Verify changing the order of levels preserves per-level results. Confirm round 65 uses a new start. Reject empty, invalid or duplicate entries. |
| I2-03 · Misleading totals | Feed two landed flights scoring 10 and 20 and one crash scoring −6. Expect 2/3 landed, peak 20 and mean 8. Verify negative-only scores, zero flights and cancellation mid-round. |
| I2-02, I2-03 · Display slows evaluation | Measure completed flights per second on the target Windows CPU with paths on and off for Dense and Gravity CNN. Check sustained memory use, resizing, stopping and repeated restarts. Check that skipping a drawing loses no scored outcomes. |
| I2-05 · Stop or failure loses results | Stop before any result, mid-round and during replay. Simulate worker failure and rapid restart. Verify final or incomplete labels, no stale paths and no automatic training. |

## Decisions before coding

| Question | Recommendation for review |
| --- | --- |
| Which option should ship? | Both, with continuous Test first. Speed alone cannot provide repeated rapid evaluation. |
| Where should speed apply? | Recorded replay and live Watch model, including the Current and Best views. Keep training, testing and scenery clocks independent. |
| How fast is useful? | Trial target of at least three completed flights per second overall over 60 seconds with Both and 15 recent paths. Repeat at one and three gravity levels, 100% and 300%, and with the display off. Record the CPU, model and actual rates. This proposed threshold awaits review and measurement. |

**Checkpoint.** Review scope, controls and the target before Stage 06. No application changes or benchmarks are part of this request.
