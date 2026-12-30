# Orbit iteration 2 · Faster demonstrations and model testing

**Instructions 019–021 · Stages 03–05 only.** These [additional requirements](03-requirements.md#iteration-2-testing-options) leave the original training workflow intact. The [readiness review](#implementation-readiness) separates recommended defaults from measurements. No application changes or benchmarks have been made for this iteration.

A presenter may want to watch one descent quickly or find out how often a controller lands. These need different clocks. At 300% a 30-second recording still takes 10 seconds. A test can finish many flights while one example plays.

**Decisions from the review.** Keep viewing speed separate from physics. Continuous Test flies one fixed controller on varied scenarios. The results appear beside the training graph. A replay shows an existing result and never generates a second result. The exact speed steps, sample targets and panel limits below are proposals.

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
4. **Read the results.** Keep the training curve visible on the left. On the right, show the test curve, completed counts and results by gravity. Keep the scores separate even when a test outperforms the saved winner.
5. **Stop and compare.** Stop accepting new work, discard unfinished flights and keep the final summary visible. Identify the controller and levels that produced it. Switching model or levels requires stopping first. Returning to Train restores the appropriate training button and never starts training automatically.

## How to compare gravity levels

**Count fresh flights per gravity.** Orbit’s [trainer](../../src/trainer.h) collects flights once per generation. Each [PPO epoch](../../src/model.cpp) divides those same flight steps into minibatches and uses them again. For example, 24 flights with three equally likely gravities yield eight flights per level *on average*. Eight PPO epochs still give only 24 starts. Random selection may leave one level underrepresented. Check actual counts across generations when assessing a training run.

Continuous Test performs no optimizer steps or training epochs. Use a **test batch** to group fresh flights for reporting. The following sampling plan applies only to continuous Test.

1. Freeze the selected controller and its matching input statistics. Use its normal evaluation actions without training noise. Use a separate repeatable random stream, independent of training and replay.
2. Choose 1–12 distinct gravity levels within the existing limits of 0.01–200. Give every level the same number of opportunities. Interleave levels so an early stop does not leave the last level waiting for every other test to finish.
3. Draw a fresh start for each flight. Use the same [spawn rules](../../src/flight.h) for all levels. Compare the mix of left and right starts, distance from the pad, height, tilt and initial speeds. If short runs repeatedly favor one level, try drawing independent starts within shared difficulty ranges while retaining the configured spawn proportions. Allow natural repeats in narrow or fixed ranges.
4. Start with **eight flights per level per batch** as a design trial. For three gravities, each batch contains 24 flights. Count only completed outcomes, including landings, crashes, offscreen losses and timeouts. Continue sampling until the user stops.
5. Keep the existing **Test gravity levels** comparison available for checking Current and Best against exactly the same 64 starts. Continuous Test uses varied starts and can produce different rates. Keep both tests independent of the training pool.

### When is the sample large enough?

Try `6.8, 8, 9.5` with the proposed batch size. These are measurement checkpoints, not automatic stopping rules.

| Completed batches | Flights per gravity | Total flights | Effect of one extra success at a fixed sample size |
| ---: | ---: | ---: | ---: |
| 1 | 8 | 24 | 12.5 percentage points |
| 8 | 64 | 192 | 1.56 percentage points |
| 32 | 256 | 768 | 0.39 percentage points |

One outcome has less influence in a larger sample. That alone cannot establish accuracy. Compare the starting-condition mix and landing rates at 64 and 256 flights **per level**, then repeat with different test seeds. If the ranking changes or one level still gets easier starts, collect more flights and review the sampling rules before claiming a difference. Measure the time this takes before settling on a default. At three flights per second overall, 768 flights would take about 4 minutes 16 seconds.

### Counting and displaying results

Give each new test flight a unique ID within its run. Credit its final outcome once. Use the same ID for history, highlight and replay. Skipping a drawing, replaying a descent or changing speed cannot add or remove a result.

For each gravity and overall, show completed flights, landings, landing rate, highest final score and mean final score. Divide total landings and total score by completed flights. Use the highest actual score even if negative. Show a dash for undefined results and report overall completed flights per second using real elapsed time.

Update the counters after each finish. Plot cumulative values after each complete test batch. If the user stops two flights into batch nine at three gravities, retain all 194 finished results and label the last batch partial. Show each actual denominator. The last balanced chart point represents 192 flights. The visible path history never defines the sample size.

## Wide-screen layout

During Test, divide the available graph area down the middle. Resizing the right-hand network panel changes the width available for both graphs equally.

```text
┌──────────────┬───────────────────────────────────────────┬─────────────────────┐
│ Test controls│          Flight view and replay           │ Current Best Design │
│              │                                           │                     │
│ Model        │                                           │   Network view      │
│ Gravities    ├─────────────────────┬─────────────────────┤   or layer editor   │
│ Results      │ Training by         │ Test by             │                     │
│ Stop test    │ generation          │ completed batch     │ ← Drag left to grow │
└──────────────┴─────────────────────┴─────────────────────┴─────────────────────┘
```

| Left half · Training | Right half · Test |
| --- | --- |
| Preserve the learning curve at the last training generation. | Plot the selected controller’s landing rate, peak score and mean score as batches finish. |
| Label the horizontal axis **Generation**. Training includes exploration. | Label the horizontal axis **Test batch**. Keep the selected controller and per-level counts visible in the test controls. |
| Keep the training series unchanged throughout Test. | Keep the latest 300 points visible and preserve cumulative totals. Retain the summary after Stop. |

Use a consistent legend, a 0–100% landing-rate scale and labeled score axes. The graphs describe different processes. A higher test rate alone does not mean the model improved during Test.

In [Main.qml](../../ui/Main.qml), dragging is currently capped at 460 pixels for Current and Best and 480 for Design. Replace those fixed ceilings with limits based on available window width. Keep separate preferred widths for viewing and editing. Allow both to grow farther left when space permits. Reserve space for the central flight controls and readable plots. If the window becomes too narrow for two plots, try stacking them with training above Test. Restore the split and preferred panel width when space returns. Resizing must leave the model, design draft and test session intact.

## Delivery sequence

Each phase has an exit check. Playback and panel resizing can be assessed independently of the evaluation worker.

| Phase | Planned work | Evidence before continuing |
| --- | --- | --- |
| A · Frozen evaluation | Reuse the [flight evaluator](../../src/trainer.h) in a test worker. Run the selected model with its own input statistics and a separate random stream. | For a supplied starting state, each controller reproduces its own evaluation actions and score. Fresh test batches cover every requested level. The next training update matches a run that skipped Test. |
| B · Continuous results | Add start, stop, per-level counters, bounded history, side-by-side charts and a wider network panel. | Results stay correct with a slow renderer, mid-batch stop, resize and restart. Training history is unchanged. |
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
- **A flat test curve can be expected.** The model is fixed. Label the chart by test batches and explain that cumulative results estimate performance. Never append them to the [training chart](../../src/scope.cpp) or promote a test score to Best.
- **Equal counts can hide uneven difficulty.** Inspect the start distributions at each level. A high overall landing rate can conceal a weak gravity level. Always keep per-level results available.
- **The panel and the charts compete for width.** Test the split at the actual display scale. A wider network should preserve access to layer controls, hover details and both chart legends.

## Implementation readiness

**Ready to begin Phase A.** No additional product decision blocks the first implementation. The following are recommended defaults for review, with checks to run during development.

| Remaining gap | Recommended behavior | How to verify it |
| --- | --- | --- |
| Two tests could compete for the same controls. | [Loading the example](../../ui/Main.qml) automatically starts the fixed gravity check. Show its status and let it finish before enabling continuous Test. Allow only one of training, fixed comparison or continuous Test to run at a time. | Load the example and immediately request Test. Verify only one worker runs. Stop and restart quickly. Earlier results must never appear in the new run. |
| The graph could look frozen at startup. | At the proposed three flights per second, eight flights at each of twelve levels take 32 seconds. Show live counts and **Batch 1 · 1/96** from the first result. Keep permanent chart points for complete, balanced batches. | Stop at 95 flights. Expect 95 counted, one partial batch and no completed point. In a fresh run, verify the first point represents eight completions at every level. |
| The screen could attribute results to the wrong model. | Keep the stopped summary labeled with its original controller, gravity list and test seed. Keep it in memory only. Clear it when starting a new test, resuming training or replacing the session. Suppress live node values from unrelated flights during test replay. | Stop a Best run, then select Current. Verify the summary still identifies Best and the plot never joins two controllers. Resume training and confirm the saved session contains no test samples. |

**First implementation check.** From the same saved session, run one branch through Test and Stop and another directly into training. Compare the next seeded generation, including weights, optimizer state, input statistics, history and winner. Resolve any difference before building the split charts. This catches accidental learning even when the test display looks correct.

## Acceptance checks

| Risk | Evidence needed before release |
| --- | --- |
| I2-01 · Playback changes the result | Replay the same recorded flight at 100%, 200% and 300%. Check identical trajectory, outcome and score, roughly half and one-third elapsed time, and no jump when speed changes midflight. Repeat with a seeded live descent if Watch model is included. |
| I2-02 · Wrong controller | Run a session where Current and Best differ. Verify each against its own recorded actions from a known start. Test unavailable Best, unapplied edits and switching selection after Stop. |
| I2-02, I2-05 · Testing accidentally trains | Compare both sets of weights, input statistics, optimizer state, training counters, history and saved winners before and after a long test. Resume and compare the next seeded generation with a control run that skipped testing. |
| I2-04 · Uneven coverage | At three gravities, check 64 then 256 fresh flights per level. Repeat with one and twelve levels, different seeds and reordered lists. Compare difficulty distributions and rate stability. Verify the separate fixed comparison still uses matched starts. |
| I2-03 · Misleading totals | Two landings scoring 10 and 20 and a crash scoring −6 give 2/3 landed, peak 20 and mean 8. Replay each twice and switch speeds. Totals must stay identical. Check negative-only scores, zero flights and cancellation mid-batch. |
| I2-03, I2-06 · Cramped layout | At 1920 and 2560 pixels wide, drag Current and Best past 460 and Design past 480. Check the equal split in Test, a stationary training curve and advancing test points. Shrink to 1080, then expand. Check the draft, node hover, labels, controls and scores at multiple display scales. |
| I2-02, I2-03 · Display slows evaluation | Measure completed flights per second on the target Windows CPU with paths on and off for Dense and Gravity CNN. Check sustained memory use, resizing, stopping and repeated restarts. Check that skipping a drawing loses no scored outcomes. |
| I2-05 · Stop or failure loses results | Stop before any result, mid-batch and during replay. Simulate worker failure and rapid restart. Verify final or incomplete labels, no stale paths and no automatic training. |

## Decisions before coding

| Question | Recommendation for review |
| --- | --- |
| How much coverage is enough? | Assess eight flights per level per test batch and compare results at 64 and 256 per level. Establish a useful precision target from those trials. |
| How far should the panel expand? | Find the minimum readable central width at several display scales. Test the proposed stacked fallback before choosing the breakpoint. |
| Where should speed apply? | Recorded replay and live Watch model, including the Current and Best views. Keep training, testing and scenery clocks independent. |
| How fast is useful? | Trial target of at least three completed flights per second overall over 60 seconds with Both and 15 recent paths. Repeat at one and three gravity levels, 100% and 300%, and with the display off. Record the CPU, model and actual rates. This proposed threshold awaits review and measurement. |

**Checkpoint.** Start with the controller isolation check. Use the working build to measure coverage, chart update delay, throughput and readable panel widths before settling on final values.
