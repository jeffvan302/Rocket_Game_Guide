# Stage 04 · Implementation plan

**Design goal** — Show how a rocket learns while keeping CPU training as fast as possible. Use a separate training process and let the interface draw recent flights at its own pace. Start with a Qt Quick and PySide6 prototype and a fresh CPU PyTorch model. The toolkit, physics language, and final art direction depend on measurements.

## Confirmed decisions

| Decision | Direction |
| --- | --- |
| D1 · A | Rebuild from scratch. Use the original project for comparison only. |
| D2 · A | Windows 11 x64 only, including integrated graphics. |
| D3 · A | Bundle the launcher, runtime, and dependencies. First launch works offline. |
| D4 · C | Train from fresh weights and use a new versioned session format. No legacy imports or exports. |
| D5 · B | Prioritize maximum training throughput. Teach the optimized solution and explain the measurements behind it. |
| D6 · A, D or E | Choose realistic 2D, realistic 2D with instruments, or 3D by the cost of showing learning in progress. Keep essential telemetry in every option. |
| Neural network | CPU only for training, inference, and evaluation in this iteration. GPU rendering is independent. Reserve any neural GPU trial for Stage 07. |

## Compare the platforms

Use the same CPU training workload to compare renderers against the [requirements](03-requirements.md). PyTorch is the first candidate. Starting fresh removes the need to preserve a particular model library.

| Windows interface | Graphics and tools | Trade-off for this project |
| --- | --- | --- |
| **Python + Qt Quick** | [PySide6](https://doc.qt.io/qtforpython-6/PySide6/QtQuick/index.html) connects to a scene rendered through [Direct3D 11 by default on Windows](https://doc.qt.io/qt-6/windows-graphics.html). | Suits a trainer with many controls and keeps programming lessons in Python. Learners also need QML. Packaging Qt and PyTorch could still be sizable. |
| **C# + WinUI 3 + Win2D** | [Win2D](https://learn.microsoft.com/en-us/windows/apps/develop/win2d/) provides GPU drawing for games and charts. | Strong Windows alternative if Qt misses the graphics targets. Adds C# and communication between two languages. |
| **Godot + GDScript** | A [dedicated 2D engine](https://docs.godotengine.org/en/stable/tutorials/2d/introduction_to_2d.html) and visual scene editor suit sprite and effects work. | Best alternative if visual editing becomes central. Keep the training simulator independent of the editor and game loop. |
| **Unreal Engine + C++ or Blueprints** | [Paper 2D](https://dev.epicgames.com/documentation/unreal-engine/2d-in-unreal-engine) supports sprites and mixed 2D/3D scenes. | Consider a small 3D comparison only if it adds clarity without reducing throughput or making distribution impractical. |

## Delivery sequence

The [Stage 05 review](05-plan-review.md#decision-record) found Phase A ready. Resolve the scoring decision before C and the overload display decision before G. Keep the [confirmed decisions](#confirmed-decisions) in force. The letters A–I identify work within Stage 06. They do not add stages to the guide.

Use the [acceptance checklist](04-acceptance-checklist.md) alongside this plan. It assigns each original requirement to a phase and describes how to verify it. The checks are planned, not executed.

### A · Establish the baseline and prove the Windows setup

- Pin the [original project](https://github.com/jeffvan302/ml_rocket_lander/tree/9a36f086a161f904ce572b5d0fdb6e85c180ba0b) and record the Windows build, drivers, dependency versions, device, thread count, seeds, and settings. Run its tests and preserve failures separately from expected behavior.
- Capture one successful flight and the three failure outcomes. Save starting states, actions, observations, scores, and terminal results. Record values as test data. Do not import any original code, weights, or sessions.
- Package a minimal window with 15 overlapping placeholder flights, a chart, a representative network, and a separate worker. Check cold launch, idle memory, package size, resizing, and clean shutdown offline on a clean Windows 11 x64 machine before investing in the full UI.
- Exercise the packaged worker with an actual CPU model update and replay recorded paths in bursts at 10, 150, and 1,000 completions per second. These are synthetic loads. Compare markers alone with a separate replay, logging missed frames, memory, and input latency. Test offline as a standard user on a clean machine. Document the integrated graphics machine, resolution, and scaling used, or label coverage unverified.

**Exit check** — A second checkout can reproduce the baseline. The packaged sample runs without a separate Python install. If packaging or rendering fails, compare the smallest failing example with Win2D or Godot before changing platforms.

### B · Build the simulator and shared settings

- Separate settings, validation, flight physics, scoring, and observation generation from the interface. Use a fixed simulation time step. Document units, signs, action limits, input order, and how each reward contributes to a score.
- Test seeded starts, gravity selection, fuel depletion, pad boundaries, angle and velocity limits, and simultaneous end conditions. Compare traces step by step against A and investigate the first divergence.
- First learner exercise — calculate one step of free fall, then run it and explain the result. Verify the instructions on a clean checkout.

**Exit check** — Replaying the four traces without graphics reproduces each outcome. Set numerical tolerances before comparing results. Explain any intentional difference. Repeat at different rendering speeds in H.

### C · Train from the command line

- Implement actor and critic, observation normalization, batched flight collection, advantage calculation, and PPO updates. Let learners inspect a single flight before batching it with others.
- Keep model selection and generation history independent of the UI. Define start, pause, resume, stop, finish, and failure transitions. Record what happens when a stop arrives during collection or an update.
- Explicitly select the CPU and report the device for both training and evaluation. Keep device selection isolated so a later benchmark can use a different backend without changing the learning algorithm. Run one generation with four games, then a longer seeded run. Check finite losses, changing weights, and counts of completed games.
- Decide [which controller earns the score](05-plan-review.md#decision-record) before coding selection. Record policy, normalization, settings, generation, and flight IDs. Preserve previous best models when rules change and compare results only under the same conditions. Keep evaluation randomness separate.
- Add optional bounded flight capture here so E can measure it. Store compact per-generation metrics separately from model snapshots. Run the four-game lesson from a clean checkout before moving on.

**Exit check** — A command-line run needs no display. Pausing completes the generation. Stopping starts no new flights and cannot promote a partial generation.

### D · Protect saved work

- Define a versioned format for this build. Validate the schema and network dimensions before changing live state. Reject unsupported files without attempting legacy deserialization. Match each model to its own normalization statistics.
- Save to a temporary file, verify it, then replace the destination. Test cancellation, a truncated file, an unsupported version, and a failed write. Keep the last valid session usable.
- Change gravity and rewards independently, then resume. For incompatible network edits, explain the reset and offer to save or cancel first.
- Save after a complete update, including a finalized partial generation on stop. Defer a mid-update request to that boundary and show its status. Restore optimizer, counters, settings, models, normalization, and training random streams together. Compare a continuous six-generation run with three generations followed by a reload and three more, on the same build and hardware. Investigate the first divergence. Reject incomplete restores without silently resetting state.

**Exit check** — Reload a session created by the new application in a fresh process, compare predictions on fixed inputs, and run another generation. Confirm that history grows and the current model continues training even if the best model was displayed.

### E · Optimize the measured bottleneck

- The [original loop](https://github.com/jeffvan302/ml_rocket_lander/blob/9a36f086a161f904ce572b5d0fdb6e85c180ba0b/rocket_lander/training.py#L643-L694) batches decisions but advances flights individually. Measure physics, normalization, CPU inference, trace capture, and PPO updates separately.
- Benchmark Python, array-based Python, and a compiled implementation of the same physics step. Include conversion costs, keep the model on CPU, and choose the fastest repeatable end-to-end result. Repeat B–D after each change.
- Repeat A with the actual trainer and bounded capture. Compare thread counts with history off, capture alone, and the prototype display. Rerun with the full interface in G. Investigate repeatable losses above the proposed 5% threshold and report the headless comparison separately.

**Exit check** — Publish the before-and-after measurements, including unsuccessful experiments. Keep an optimization only if the gain repeats without breaking flight behavior, learning quality, or saved sessions.

### F · Connect the desktop controls and worker

- Build the adaptive three-panel window and bind every setting to the same validation rules as the command line. Enable actions according to the session state.
- Send commands to the worker with a session ID. Acknowledge requests immediately and report completion separately. Limit queued updates, reject stale messages, and keep final results even when intermediate updates are skipped.
- Test rapid clicks, repeated sessions, loading after a run, closing during training, and a worker failure. Show recovery instructions, keep saved work intact, and ensure no worker is left running.

**Exit check** — A learner can configure, train, pause, save, reload, resume, and stop entirely from the desktop. Match a seeded command-line run and verify that the window responds throughout.

### G · Show learning during training and evaluation

- Resolve the [overload choice](05-plan-review.md#decision-record) using A and E. Label any separate replay with the flight ID and exclude it from live counts. Keep commands and final metrics independent of disposable display messages.
- Display the [recent flight history](#recent-flight-display) during training. Update metrics, charts, and the network after every generation. Cache layout and redraw only changed content. Compare large and default networks.
- While paused or finished, switch to continuous evaluation. Keep evaluation counters separate from training outcomes. Use the selected model and its normalization state. Show its telemetry, last outcome, and running counts. Test switching models, loading a session, and resizing while a flight is in progress.

**Exit check** — Compare displayed scores, network weights, and outcomes against recorded data. Verify that evaluation leaves the training history, weights, and normalization unchanged.

### H · Finish the artwork and check responsiveness

- Start with an instrumented 2D sketch. Compare representative 2D and 3D prototypes before producing finished assets for the selected view.
- Add the [art layers](#rocket-art-and-effects) individually. Keep editable source art and document export sizes, pivots, and asset origins. Add a reduced-effects option if profiling shows a need.
- Verify a clean first run on integrated graphics. Compare identical traces in realistic 2D, instrumented 2D, and a simple 3D view using the same 2D flight physics. Keep the controls and telemetry usable if advanced effects are disabled.
- Compare identical recorded flights at different frame rates, DPI settings, and window sizes. Check text contrast, keyboard navigation, and whether a learner can read the touchdown result at a glance.

**Exit check** — Effects leave the physics trace unchanged. Record frame times with each layer on and off and demonstrate the controls on the smallest agreed display.

### I · Package, teach, and hand off to review

- Build the self-contained Windows 11 x64 distribution, document dependencies and notices, and test offline first launch, relaunch, writable save locations, spaces in paths, CPU operation without any GPU compute runtime, and normal shutdown under a standard user account.
- Run every [acceptance check](04-acceptance-checklist.md) on the release candidate. Repeat the benchmarks below. Distinguish failures from tests that could not run.
- Have a learner follow the guide from a fresh checkout through training and resumed playback. Fix missing steps, record remaining risks, and give [Stage 07](07-code-review.md) the revision, reports, and reproducible failure cases.

**Exit check** — Every requirement has a recorded result or an explicit gap. Development remains open until the final review and required fixes are complete.

**At the end of each phase**, update the lesson with the concept, exact PowerShell commands, expected output, a common mistake, and a recovery step. Run relevant regression checks, commit the work, push to GitHub, and record the revision so learners can return to it.

## Recent flight display

**What the learner sees.** The newest rocket flies in full contrast, with its path and touchdown point visible. Older rockets and paths fade into the background. A landing gets a check mark and a crash gets a cross at the actual contact position. Use a distinct boundary arrow for an offscreen loss and a clock for timeout. Show the generation and flight number. Use labels and shapes so color is optional.

**What counts as recent.** Start with the last 15 completed training flights across generation boundaries. Test capacities of 10, 15, and 20. Order by completion sequence, including failures. A flight is one episode. A generation collects flights. Repeating PPO optimization epochs over the same data adds no flights.

| With 10 games per generation | Flights in a 15-flight window |
| --- | --- |
| After generation 1 | 1–10 |
| After generation 2 | 6–20 |
| After generation 5 | 36–50, with 50 brightest |

**How to keep training independent**

1. While collecting flights, sample compact positions, headings, and thrust from the real simulator into bounded per-flight buffers. Always keep the initial and terminal states. Reuse memory and cap samples per flight. Avoid any second physics run or neural inference for the display.
2. Publish completed traces into a fixed-size circular buffer with session, generation, flight ID, completion order, and outcome. Publish lightweight snapshots without waiting for the renderer. A slow renderer can skip intermediate snapshots and still retrieve the newest window. Keep complete training statistics separately.
3. Animate new paths together at a readable pace. Hold the last pose and marker after each path ends. Fade each trace by how many newer flights have completed. Evict the oldest on overflow. If completions arrive faster than playback, prioritize the latest window and terminal markers over finishing every animation.
4. Display the landing count and denominator for the visible window alongside the full generation's landing rate and mean score. Label partial generations. The short window can overrepresent quick crashes. Use full-generation metrics to assess progress.
5. On pause or stop, retain the final training snapshot for inspection alongside the separate evaluation mode. Resume with that session's history. Clear the visual buffer on a new run, file load, or incompatible scene change. Ignore obsolete worker messages. Headless training bypasses capture entirely.

**Under load**, first reduce decorative effects and redraw frequency, then simplify paths and older rockets. Preserve outcome locations, order, and full metrics. Keep an off switch for benchmarking. Do not slow the simulation to synchronize with the animation.

## Rocket art and effects

- For the initial 2D candidate, draw an original high-resolution rocket with a clear nose, contrasting fins, and visible landing legs. Export a transparent body sprite and rotate it around the simulated center of mass. Keep the collision shape independent of the artwork.
- Anchor a separate animated exhaust sprite at the nozzle. Use throttle for flame length and gimbal angle for direction. Pack animation frames into a [sprite sheet](https://doc.qt.io/qt-6/qml-qtquick-sprite.html).
- Build the sky and terrain as separate background layers. Keep the pad distinct from the ground, and scale the scene with the window without stretching the rocket.
- Add a short fading trail, a pad shadow, and a small burst of dust at touchdown. Cap particle counts and compare playback with effects on and off. Keep the pad edges and telemetry readable at the smallest supported window size.

## Proposed performance checks

The first test machine runs Windows 11 Pro with a Ryzen 9 5900X and Radeon RX 6700 XT. These targets apply to this machine. No benchmarks have run yet.

| Question | How to test it |
| --- | --- |
| Does training improve? | Compare five runs after warm-up per version with the same seeds, settings, and workload. Aim for twice the original median simulation steps per second. Also report games per second, landing rate, and mean score so quicker crashes cannot masquerade as improvement. |
| What does the live view cost? | Compare CPU training headless, window open with history disabled, capture only, and full display at 10, 15, and 20 traces. Record steps per second, frames, peak memory, and dropped display updates. |
| Does playback stay smooth? | Target 60 frames per second at 1920 × 1080. Aim for 95% of frames within 16.7 ms with effects, charts, and network visible. Check resizing and larger networks separately. |
| Does it feel lightweight? | Measure installed size, cold launch time, and idle memory against the original. During training, aim for visible button feedback within 100 ms even when a pause must wait for a generation to finish. |

### Make the comparison reproducible

Use the same recorded actions for physics timing and identical fresh weights within the new trainer and matched seeds for comparisons with the original. As a starting workload, use five seeds (11–15), one warm-up generation excluded from timing, and ten measured generations of 32 games per seed. Test both the default model and a 64–64 model. Compare the original and candidate on the same device first. Run headless and with the window open to separate the interface cost. Record raw timings and variability alongside medians.

Compare trained and untrained models on a shared set of unseen starting conditions. Store actual starts independently of worker order. Keep these cases separate from model selection. Compare equal simulated step counts and equal wall time across seeds and gravity settings. Record the step budget, time budget, and acceptable variability from baseline runs before testing a candidate. An all-zero result requires a longer trial. Report crashes, offscreen losses, and timeouts as well as landings. Investigate any drop in landing rate before claiming a speed improvement. A short benchmark cannot establish long-term learning quality.

For playback, record one minute of the same flight sequence with effects disabled and enabled. Log the slowest frames as well as the 95th percentile. Measure button feedback separately from the time to finish a generation. Record the build, display scaling, and actual graphics and training devices for each run.

## Experiments and review cycle

| Experiment | Evidence to bring to Stage 07 |
| --- | --- |
| Python versus compiled physics | Trace agreement, physics time and total CPU training throughput including data conversion. |
| Qt Quick and alternative renderers | Compare frame times, input latency, display lag, and training throughput using identical flights and window dimensions. Try another toolkit if Qt misses the goals. |
| Realistic 2D, instrumented 2D, and 3D | Compare visual clarity and performance with the same 15 flights. Compare 10 and 20 on the leading options. Favor the clearest view among those with equivalent training speed. |
| Memory and distribution | Measure idle and peak memory, growth across repeated runs, packaged and installed sizes, offline launch time, and cost of bundled dependencies. |
| Optional Stage 07 device trial | Keep CPU as the shipping configuration. If a compatible test backend is available, benchmark CPU and GPU separately in a test build using the same models and workload, including transfers and simultaneous rendering. Otherwise record the gap. |

Calculate display overhead as `100 × (1 − visible steps/s ÷ history-off steps/s)` for matched runs. Report the headless comparison too. Repeat runs to separate measurement noise from consistent losses. Rank correct designs by throughput. The 2× speed and 60 FPS figures are experimental targets, not guarantees or ceilings.

**Next** — Begin with Phase A when development starts. Follow the [Stage 05 decision record](05-plan-review.md#decision-record). At [Stage 07](07-code-review.md), use measured results to reopen the affected phases, plan changes, rerun the comparisons, and review again. Keep CPU training unless a subsequent decision changes it.
