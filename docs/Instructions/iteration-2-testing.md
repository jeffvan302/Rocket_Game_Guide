# Orbit iteration 2 · Faster demonstrations and model testing

**Instructions 019–024 · Stages 2–6.** These [additional requirements](02-requirements.md#iteration-2-testing-options) leave the original training workflow intact. The [readiness review](#implementation-readiness) separates recommended defaults from measurements. Jump to the [implementation](#stage-5--implement-the-plan) or [verification results](#stage-6--code-review---be-critical--bug-fixes).

## Stage 2 · Define requirements

We kept the existing repository and expanded the requirements. A presenter may want to watch one descent quickly or find out how often a controller lands. These need different clocks. At 300% a 30-second recording still takes 10 seconds. A test can finish many flights while one example plays.

**Decisions from the review.** Keep viewing speed separate from physics. Continuous Test flies one fixed controller on varied scenarios. The results appear beside the training graph. A replay shows an existing result and never generates a second result. The plan below records the starting proposals. The implementation section records the choices that shipped.

| What the learner wants | Proposed action | What advances |
| --- | --- | --- |
| Finish watching this descent sooner | Choose 100%, 150%, 200%, 250% or 300% | Viewing time. Default to 100%. |
| See many new attempts by one model | Choose Current or Best and start Test | Completed test flights and test statistics |
| Compare both controllers on a fixed sample | Keep the existing **Test gravity levels** button | One report on 64 matched starts per level |
| Improve the controller | Keep **Start training** and **Resume training** | Training generations, weights and learning history |

## Stage 3 · Backend implementation

Plan a test runner that owns a snapshot of the controller, generates new flights and reports results. The interface can replay a recorded path without asking the runner to fly again.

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

In [Main.qml](../../ui/Main.qml), dragging was originally capped at 460 pixels for Current and Best and 480 for Design. Replace those fixed ceilings with limits based on available window width. Keep separate preferred widths for viewing and editing. Allow both to grow farther left when space permits. Reserve space for the central flight controls and readable plots. If the window becomes too narrow for two plots, try stacking them with training above Test. Restore the split and preferred panel width when space returns. Resizing must leave the model, design draft and test session intact.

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

## Stage 4 · Critical review of the plan and assumptions

- **A training loop with updates disabled can still change the session.** [Trainer::generation](../../src/trainer.h) samples exploratory actions, collects input statistics and ranks winners. Keep Test on the evaluation path. Never silently substitute Current for a missing Best.
- **An animation frame can be dropped. A result cannot.** The [display channel](../../src/channel.h) can skip a busy frame. Accumulate results in the worker, publish cumulative totals with a run ID and require a final summary on stop. If the worker fails, label the last confirmed totals incomplete. Reject old messages after restart.
- **A speed control could restart the very flight being demonstrated.** [Desk::view](../../src/desk.h) clears the current replay. Change speed independently. A viewer watching a new descent uses a different clock from someone replaying a recorded path. Supporting both requires testing both clocks.
- **A flat test curve can be expected.** The model is fixed. Label the chart by test batches and explain that cumulative results estimate performance. Never append them to the [training chart](../../src/scope.cpp) or promote a test score to Best.
- **Equal counts can hide uneven difficulty.** Inspect the start distributions at each level. A high overall landing rate can conceal a weak gravity level. Always keep per-level results available.
- **The panel and the charts compete for width.** Test the split at the actual display scale. A wider network should preserve access to layer controls, hover details and both chart legends.

## Implementation readiness

**Stage 4 decision.** No additional product decision blocks the first implementation. The following are recommended defaults for review, with checks to run during development.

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


## Stage 5 · Implement the plan

Use the [Windows build instructions](05-implement-the-plan.md) and the [application walkthrough](../../README.md#test-a-controller-without-training). Reproduce this iteration in the following order.

1. Write the [isolation check](../../tests/trainer.h) first. Train a short run, duplicate the saved session and take only one branch through Test. Train both branches one more generation. Compare their saved contents, omitting only the timestamp. This checks the optimizer and future learning as well as the visible scores.
2. In [Evaluation](../../src/evaluation.h), copy the selected actor and its input statistics from the same controller. Draw from a private random stream. Sort the distinct gravity levels and visit each once per round. Run the existing flight simulator to a terminal result before updating either total. Cancel an unfinished flight without counting it.
3. Run that loop on a CPU thread. Publish the first result, then the latest totals roughly every 100 ms, and always publish a final report. The interface can skip a display update because the worker already counted every finish. Keep up to 300 cumulative chart points and 10, 15 or 20 recent paths. Off skips new path recordings.
4. In [Desk](../../src/desk.h), allow only one of training, continuous testing and the fixed comparison at a time. A stopped test keeps its own controller label, seed and gravity rows in memory. Each new run owns a fresh worker and report. Keep test results out of the saved training session.
5. Connect [the controls](../../ui/Main.qml) to [the flight view and charts](../../src/scope.cpp). Multiply elapsed viewing time by 1 to 3 in half steps. Keep the simulator step and scenery clock unchanged. Give each plot half the chart space at a combined width of at least 560 logical pixels. Stack below that. Let the network and editor each remember a width up to 48% of the window while reserving 440 pixels for the center.
6. Build with `pwsh -File build.ps1 -Package` and run `pwsh -File tests/release.ps1`. The [interface test](../../tests/designer.h) loads the Gravity CNN, runs the fixed comparison, tests Best, resizes both panels, changes speed, stops, switches to Current and starts another test. Inspect `continuous.png` and `small.png` in the new folder printed by the release script under `build/release tests`.

## Stage 6 · Code Review - Be Critical / Bug fixes

### What the checks caught

- On an early stop, charting the partial batch as a complete point would imply equal coverage. At 194 finishes across three levels the counters show 65, 65 and 64. The last balanced point represents 192 flights. At 95 finishes across twelve levels the chart is still empty. Flight 96 supplies the first point.
- A perfect landing rate can cover the entire peak-score line if both sit on the upper edge. The score scale now leaves headroom. The landing scale stays at 0–100%. In the interface tests, 1920×950 showed equal plots, 1080×660 stacked them and expanding restored the wider network. The tests also exercised the compact layout at 125% scale.
- Changing playback speed preserves the recording and its position. Separate tests replay a flight at 100%, 200% and 300% and compare the same seeded live descent at all three speeds. A simulated controller failure leaves the last complete count intact. A rapid restart receives a fresh report.
- The two training branches produced identical saved state after the next generation. Running the tests with and without recorded paths also produced identical scores for the same seed and flight count.

### How much do the starting conditions vary?

The example’s Current controller landed all 1,536 flights across two seeds and three gravities. The first 64 flights per level are part of the 256. The table shows how many launches started to the left of the pad and the mean absolute horizontal distance from it. Columns follow gravity order 6.8, 8, 9.5.

| Seed | Flights per level | Left starts | Mean distance in meters |
| --- | ---: | --- | --- |
| 99 | 64 | 33, 25, 29 | 33.5, 35.6, 32.8 |
| 99 | 256 | 126, 134, 132 | 34.2, 34.1, 32.6 |
| 101 | 64 | 28, 30, 27 | 34.8, 35.5, 34.9 |
| 101 | 256 | 124, 121, 112 | 33.3, 34.3, 34.7 |

Eight flights per level makes a useful chart interval. For comparisons, inspect at least the 64 and 256 checkpoints and repeat with another seed. Equal counts still leave differences in starting conditions. Perfect observed scores on these levels give little evidence about harder settings. Try another gravity range or a less trained model before drawing conclusions. For a controlled comparison of Current and Best, use the fixed check in Physics.

### Sustained testing on Windows 11 x64

These are completed **test flights per second**, rounded to the nearest flight. Each run lasted 60 seconds on an AMD Ryzen 9 5900X. Four instances ran together for each display setting using the offscreen Qt software renderer at 1380×880. The **Both** setting recorded 15 recent paths and played one in the foreground. The profiling build preceded the final score display adjustments. These figures describe this workload and machine. They do not measure PPO updates or physical monitor latency.

| Current controller | Gravity | Both 100% | Both 300% | Off |
| --- | --- | ---: | ---: | ---: |
| Default untrained dense | 8 | 10,225 | 10,128 | 13,139 |
| Default untrained dense | 6.8, 8, 9.5 | 9,555 | 9,506 | 12,393 |
| Trained Gravity CNN | 8 | 2,446 | 2,427 | 2,864 |
| Trained Gravity CNN | 6.8, 8, 9.5 | 2,451 | 2,448 | 2,872 |

All runs cleared the target of three flights per second. The untrained dense controller landed zero times. Flight lengths and model cost both affect throughput. Across all runs the 95th percentile of frame intervals was 17.7–18.2 ms. Working sets sampled at 19, 38 and 57 seconds ranged from 144.9 to 148.5 MiB per process. Longer sessions and other graphics drivers remain unmeasured.

**Why run a longer test?** With three levels at 100%, Current landed 147,024 of 147,062 flights. All 38 misses occurred at 9.5. A single decimal place would have displayed 100.0% overall. The interface now shows 99.97% for this case and reserves 100% for a perfect record. The shorter samples above missed this weakness entirely.

Repeat one measurement from the repository root in PowerShell. Omit `--load` for the default dense controller, add `--fast` for 300%, or change `--profile 2` to `--profile 3` for Off. The JSON field `fps` counts completed flights per second.

```powershell
$env:QT_QPA_PLATFORM = "offscreen"
$env:QT_QUICK_BACKEND = "software"
$env:QT_QPA_FONTDIR = "$env:SystemRoot\Fonts"
.\dist\Orbit\Orbit.exe gui --profile 2 --test-pool "6.8,8,9.5" --load examples/Gravity-CNN.orbit
```

## Follow-up review

Instruction 023 reviewed [revision faa1926](https://github.com/jeffvan302/Rocket_Game_Guide/commit/faa19268298db2daa3f3cc4980dc883206906452) on Windows. The Release build, both CTest suites and `tests/release.ps1` passed with offscreen Qt rendering. The following checks describe the original failures. Instruction 024 [fixed and retested all four](#verifying-the-four-fixes).

### High · Wrong controller in an automated benchmark

From the project root, choose a filename that does not exist and run the following command.

```powershell
.\dist\Orbit\Orbit.exe gui --profile 2 --test-pool 8 --load missing-session.orbit
$LASTEXITCODE
```

[The profiler](https://github.com/jeffvan302/Rocket_Game_Guide/blob/faa19268298db2daa3f3cc4980dc883206906452/main.cpp#L74) continued after [the load attempt](https://github.com/jeffvan302/Rocket_Game_Guide/blob/faa19268298db2daa3f3cc4980dc883206906452/src/desk.h#L357) reports an error to the interface. In this run it completed 890,470 flights with Current at update zero and exited with code 0. The requested controller was never loaded. This made unattended comparisons unreliable. A missing or invalid session should produce a nonzero exit code before any flights, and a valid session should identify the expected controller.

### Medium · Test controls can discard training recordings

Finish a generation with 15 recorded paths in Both. Select Test, choose Off, start and stop testing, then return to Train and select Both. An isolated Qt test using the same [mode-switching code](https://github.com/jeffvan302/Rocket_Game_Guide/blob/faa19268298db2daa3f3cc4980dc883206906452/src/desk.h#L34) counted 15 training recordings after Stop test and zero on returning to Train. Review flights became unavailable. The generation history remained intact. The reverse transition also matters. Reducing history to 10 in Train and restoring it to 15 left only 10 recorded test paths. Check both directions with independent buffers before closing this issue.

### Medium · Invalid command-line options change the experiment

Run `Orbit.exe headless-train --games 2 --generations 1 --multi typo --pool "6.8,8,9.5" --save check.orbit` in a disposable folder. The [option parser](https://github.com/jeffvan302/Rocket_Game_Guide/blob/faa19268298db2daa3f3cc4980dc883206906452/main.cpp#L188) accepted the typo, disabled the pool and trained at gravity 9.5. Invalid text supplied to `--seconds` and `--interval` also returned success with both limits disabled. A regression check should require clear errors before training begins.

### Low · An old screenshot can satisfy a new release check

In a disposable test directory, copy an earlier `continuous.png`, mark that copy read-only and run `Orbit.exe gui --design-test`. The test returned success and the original timestamp remained unchanged. The [capture](https://github.com/jeffvan302/Rocket_Game_Guide/blob/faa19268298db2daa3f3cc4980dc883206906452/tests/designer.h#L201) ignored the save result and the [release check](https://github.com/jeffvan302/Rocket_Game_Guide/blob/faa19268298db2daa3f3cc4980dc883206906452/tests/release.ps1#L31) only looked for an existing file. Verify that each required screenshot was written successfully during the current run.

## Verifying the four fixes

Instruction 024 completed the Stage 6 fixes. To verify them, run `pwsh -File build.ps1 -Package` and then `pwsh -File tests/release.ps1` from the repository root. The [release script](../../tests/release.ps1) checks the exit status and error text of expected failures. A run that starts training or prints benchmark results during one of these checks fails.

1. **Verify the controller.** The [startup code](../../main.cpp) now checks whether the requested session loaded before it starts a profile. Repeat the missing-file example above and try an invalid session. Both should fail before the first flight. As a positive check, the 60-second profile of the saved Gravity CNN reported Current at update 20,904, matching the session, with 174,925 completed flights across three gravities. The flight count depends on the machine and workload.
2. **Preserve recordings in both directions.** [Desk](../../src/desk.h) keeps separate display modes, history limits and replay selections for Train and Test. The [interface test](../../tests/designer.h) switches Test to 10 and Off. After stopping, it compares all 15 original training paths and opens Review flights. It also checks that changing Train to 10 and back leaves 15 stopped test paths intact. Reducing a history limit still trims that tab’s own recordings.
3. **Reject invalid options before training.** Repeat the typo example. Check that the program exits with an error and creates no session. Use true or false for `--multi`, nonnegative whole numbers for `--seconds` and `--interval`, and 0–20 for `--capture`. Zero disables the corresponding option. Profile modes are 0–3 and `--traces` accepts 10–20.
4. **Require new screenshots.** Each release run uses a fresh directory. The script places a read-only image at the first capture path and verifies that the interface test reports the failed write. It then removes its test copy, reruns the interface test and checks that all 11 expected images are present and nonempty. This validates file production. Visual inspection remains useful for clipping and readability.
