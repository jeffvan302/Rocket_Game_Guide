# Stage 3 · Backend implementation

**Orbit example.** This plan describes the simulator, trainer and saved sessions, how the interface uses them, and which checks will prove they work. Review the plan in [Stage 4](04-plan-review.md) before [implementing it in Stage 5](05-implement-the-plan.md).

**Iteration 2.** See the [workflow and delivery sequence](iteration-2-testing.md#delivery-sequence) for faster demonstrations, continuous testing, gravity coverage and a wider network workspace. The original nine phases below remain the baseline.

**Design goal** — Maximize improvement in safe landings per second of CPU training while showing learners how the controller improves. Run the trainer separately from the display. Benchmark a native C++ trainer using LibTorch against Python PyTorch. Start with Qt Quick for the interface and choose the final stack from measured results.

## Confirmed decisions

| Decision | Direction |
| --- | --- |
| D1 · A | Rebuild from scratch. Use the original project for comparison only. |
| D2 · A | Windows 11 x64 only, including integrated graphics. |
| D3 · A | Bundle the launcher, runtime, and dependencies. First launch works offline. |
| D4 · C | Train from fresh weights and use a new versioned session format. No legacy imports or exports. |
| D5 · B | Prioritize successful learning per elapsed second. Use raw throughput to diagnose costs. Teach the optimized solution and explain the measurements behind it. |
| D6 · A, D or E | Choose realistic 2D, realistic 2D with instruments, or 3D by the cost of showing learning in progress. Keep essential telemetry in every option. |
| Neural network | CPU only for training, inference, and evaluation in this iteration. GPU rendering is independent. Reserve any neural GPU trial for Stage 6. |
| Best controller · A | Save the exact pre-update controller and normalization state that earned the winning complete generation's score. |
| Training display | Offer fading history, one human-speed replay, and both together. Compare usability and speed before choosing the default. |

## Compare the platforms

Use the same CPU training workload to compare renderers against the [requirements](02-requirements.md). PyTorch is the first candidate. Starting fresh removes the need to preserve a particular model library.

| Windows interface | Graphics and tools | Trade-off for this project |
| --- | --- | --- |
| **C++ + Qt Quick** | [Qt Quick's C++ API](https://doc.qt.io/qt-6/qtquick-index.html) connects a native application to QML. | First native candidate. A separate LibTorch worker allows a Python-free runtime. Check Windows deployment, frame pacing, and build complexity. |
| **Python + Qt Quick** | [PySide6](https://doc.qt.io/qtforpython-6/PySide6/QtQuick/index.html) connects to a scene rendered through [Direct3D 11 by default on Windows](https://doc.qt.io/qt-6/windows-graphics.html). | Suits a trainer with many controls and keeps programming lessons in Python. Learners also need QML. Packaging Qt and PyTorch could still be sizable. |
| **C# + WinUI 3 + Win2D** | [Win2D](https://learn.microsoft.com/en-us/windows/apps/develop/win2d/) provides GPU drawing for games and charts. | Strong Windows alternative if Qt misses the graphics targets. Adds C# and communication between two languages. |
| **Godot + GDScript** | A [dedicated 2D engine](https://docs.godotengine.org/en/stable/tutorials/2d/introduction_to_2d.html) and visual scene editor suit sprite and effects work. | Best alternative if visual editing becomes central. Keep the training simulator independent of the editor and game loop. |
| **Unreal Engine + C++ or Blueprints** | [Paper 2D](https://dev.epicgames.com/documentation/unreal-engine/2d-in-unreal-engine) supports sprites and mixed 2D/3D scenes. | Consider a small 3D comparison only if it adds clarity without reducing throughput or making distribution impractical. |

## CPU trainer comparison

[LibTorch](https://docs.pytorch.org/cppdocs/frontend) exposes PyTorch tensors, automatic differentiation, neural networks, and optimizers directly to C++. Use it for the actor, critic, and PPO updates. Qt Quick handles input, drawing, and animation. Keep tensor operations and simulation off the UI thread. Exchange compact flight and metric snapshots instead of sending individual physics steps to QML.

| Trial | Hold constant | Question |
| --- | --- | --- |
| Python PyTorch with Python physics | CPU model, seeded starts and settings | Where does the baseline spend time? |
| Python PyTorch with compiled physics | Same trainer and flight inputs | How much does moving physics alone help? |
| C++ LibTorch with the same compiled physics | Same physics, tensor precision, model, batch size, CPU threads and PPO settings | What changes when the training loop also moves to C++? |
| Qt Quick with C++ versus PySide6 | Same worker, recorded trajectories, QML scene, display size and update rates | Which interface offers smoother frame delivery and lower input delay? |

Use matched PyTorch releases where available. Log library versions, compiler options and thread settings. For native Windows trials, use an optimized x64 build with matching Release CPU libraries and package required DLLs. Follow the [LibTorch Windows build guidance](https://docs.pytorch.org/cppdocs/installing.html). Check offline startup on a clean machine. A switch to C++ may reduce loop and conversion costs. Its effect on learning speed remains unmeasured.

## Delivery sequence

The [Stage 4 decisions](04-plan-review.md#decision-record) are settled. Start with Phase A. Keep the [confirmed decisions](#confirmed-decisions) in force. The letters A–I identify work within Stage 5. They do not add stages to the guide.

Use the [acceptance checklist](03-acceptance-checklist.md) alongside this plan. It assigns each original requirement to a phase and describes how to verify it. The checks are planned, not executed.

### A · Establish the baseline and prove the Windows setup

- Pin the [original project](https://github.com/jeffvan302/ml_rocket_lander/tree/9a36f086a161f904ce572b5d0fdb6e85c180ba0b) and record the Windows build, drivers, dependency versions, device, thread count, seeds, and settings. Run its tests and preserve failures separately from expected behavior.
- Capture one successful flight and the three failure outcomes. Save starting states, actions, observations, scores, and terminal results. Record values as test data. Do not import any original code, weights, or sessions.
- Package a minimal window with 15 overlapping placeholder flights, a chart, a representative network, and a separate worker. Check cold launch, idle memory, package size, resizing, and clean shutdown offline on a clean Windows 11 x64 machine before investing in the full UI.
- Build small Python PyTorch and native LibTorch CPU trials with identical input tensors and a single optimizer step. Compare model outputs, losses, gradients, and parameter changes within declared tolerances. Confirm native startup without Python installed.
- Exercise the packaged worker with an actual CPU model update and replay recorded paths in bursts at 10, 150, and 1,000 completions per second. These are synthetic loads. Compare history alone, replay alone, and the combined display, logging missed frames, memory, and input latency. Test offline as a standard user on a clean machine. Document the integrated graphics machine, resolution, and scaling used, or label coverage unverified.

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
- **Before collection**, freeze the current weights, action distribution, and observation statistics for the generation. Keep a separate accumulator for the next generation. Record controller, normalization, settings, generation, and flight IDs. Use independent randomness for evaluation and replay selection.
- **Before the PPO update**, rank only complete generations with matching rules by landing rate, then mean score. On a win, deep-copy the frozen controller, its normalization, configuration, and metrics. Keep the incumbent on an exact tie. A later optimizer step must never mutate the winner. Preserve earlier winners in separate groups when the task changes.
- **After the update**, use the updated controller and new statistics for subsequent training. The current controller is the resume point. A single exceptional flight may feature in a replay but cannot promote its controller.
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
- Run the [CPU trainer comparison](#cpu-trainer-comparison). Include array-based Python in the physics trials. Check conversion costs and repeat B–D after each change. Select by [learning progress](#learning-progress-per-second) across seeds and confirm final landing quality.
- Repeat A with the actual trainer and bounded capture. Compare thread counts with history off, capture alone, and the prototype display. Rerun with the full interface in G. Investigate repeatable losses above the proposed 5% threshold and report the headless comparison separately.

**Exit check** — Publish the before-and-after measurements, including unsuccessful experiments. Keep an optimization only if the gain repeats without breaking flight behavior, learning quality, or saved sessions.

### F · Connect the desktop controls and worker

- Build the adaptive three-panel window and bind every setting to the same validation rules as the command line. Enable actions according to the session state.
- Send commands to the worker with a session ID. Acknowledge requests immediately and report completion separately. Limit queued updates, reject stale messages, and keep final results even when intermediate updates are skipped.
- Test rapid clicks, repeated sessions, loading after a run, closing during training, and a worker failure. Show recovery instructions, keep saved work intact, and ensure no worker is left running.

**Exit check** — A learner can configure, train, pause, save, reload, resume, and stop entirely from the desktop. Match a seeded command-line run and verify that the window responds throughout.

### G · Show learning during training and evaluation

- Provide a live mode selector for history, replay, and combined views. Switching modes must leave the trainer, counters, and learning state intact. Label any separate replay with the flight ID and exclude it from live counts. Keep commands and final metrics independent of disposable display messages.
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
- Run every [acceptance check](03-acceptance-checklist.md) on the release candidate. Repeat the benchmarks below. Distinguish failures from tests that could not run.
- Have a learner follow the guide from a fresh checkout through training and resumed playback. Fix missing steps, record remaining risks, and give [Stage 6](06-code-review.md) the revision, reports, and reproducible failure cases.

**Exit check** — Every requirement has a recorded result or an explicit gap. Development remains open until the final review and required fixes are complete.

**At the end of each phase**, update the lesson with the concept, exact PowerShell commands, expected output, a common mistake, and a recovery step. Run relevant regression checks, commit the work, push to GitHub, and record the revision so learners can return to it.

## Recent flight display

**Selectable modes** — Test the same training session in each mode. Keep Off as a measurement control.

- **History** shows recent real flights together, fading by completion order.
- **Replay** shows one recorded path at human speed. Use recorded simulation times, keep a bounded copy until playback ends even if it leaves the window, then select from the latest completed set. No re-simulation or extra model call is needed.
- **Both** overlays a clearly labeled foreground replay on the fading history. Keep its original flight ID and outcome. Never count it twice.

**Which flight to feature** — Start with the latest completed flight as a comparison baseline. Prototype a “Best recent flight” selector over the current window. Decide its ranking metric later. Compare landing accuracy, touchdown speed, and fuel remaining as possible criteria, including how to handle ties and windows with no successful landings. Label selected highlights and keep the full generation success rate visible so a highlight cannot pass for typical performance. This selector never changes training rewards, statistics, or the saved best controller.

**What the learner sees in history.** The newest rocket flies in full contrast, with its path and touchdown point visible. Older rockets and paths fade into the background. A landing gets a check mark and a crash gets a cross at the actual contact position. Use a distinct boundary arrow for an offscreen loss and a clock for timeout. Show the generation and flight number. Use labels and shapes so color is optional.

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

## Learning progress per second

Use this proposed interpretation of “training results per second” for implementation trials. Freeze the workload, time budget, evaluation schedule, and success criteria before comparing candidates.

1. Evaluate each initial controller on the same reserved starting states. Repeat at fixed elapsed training times using the latest fully updated controller with its matching normalization. Keep these evaluation flights out of training, replay, and winner selection. Use a separate untouched test set to confirm the final choice.
2. **Primary comparison** — Compare landing success at equal elapsed time. Report progress as `(landing percentage at time T − initial landing percentage) / T in seconds`. Improving from 20% to 50% in 60 seconds gives 0.5 percentage points per second. Show both endpoints so a weaker start cannot win on improvement alone.
3. **Confirm sustained learning** — Record time to reach a predeclared landing-rate target on consecutive checks and the fraction of seeds reaching it. Report unreached targets explicitly. Use the whole learning curve and final held-out success to detect regressions or saturation.
4. Time the complete training workload, including data movement and visualization overhead. Run benchmark evaluations on saved snapshots outside the timed loop and report their cost separately. Report per-seed values, medians and variability. Keep successful landings, total flights, environment steps and optimizer updates per second as diagnostics. A faster loop alone cannot win.

## Proposed performance checks

The first test machine runs Windows 11 Pro with a Ryzen 9 5900X and Radeon RX 6700 XT. These targets apply to this machine. No benchmarks have run yet.

| Question | How to test it |
| --- | --- |
| Does training improve? | Compare success at matched time budgets, improvement per second and time to sustained target. Report failures, score, and throughput alongside these results. |
| What does the live view cost? | Compare CPU training headless, window open with history disabled, capture only, and full display at 10, 15, and 20 traces. Record learning progress, steps per second, frame times, peak memory, and dropped display updates. |
| Does playback stay smooth? | Target 60 frames per second at 1920 × 1080. Aim for 95% of frames within 16.7 ms with effects, charts, and network visible. Check resizing and larger networks separately. |
| Does it feel lightweight? | Measure installed size, cold launch time, and idle memory against the original. During training, aim for visible button feedback within 100 ms even when a pause must wait for a generation to finish. |

### Make the comparison reproducible

Use the same recorded actions for physics timing and identical fresh weights within the new trainer and matched seeds for comparisons with the original. For short timing diagnostics only, use five seeds (11–15), one warm-up generation excluded from timing, and ten measured generations of 32 games per seed. Test both the default model and a 64–64 model. Compare the original and candidate on the same device first. Run headless and with the window open to separate the interface cost. Record raw timings and variability alongside medians.

Compare trained and untrained models on a shared set of unseen starting conditions. Store actual starts independently of worker order. Keep these cases separate from model selection. Compare equal simulated step counts and equal wall time across seeds and gravity settings. Record the step budget, time budget, and acceptable variability from baseline runs before testing a candidate. An all-zero result requires a longer trial. Report crashes, offscreen losses, and timeouts as well as landings. Investigate any drop in landing rate before claiming a speed improvement. A short benchmark cannot establish long-term learning quality.

For playback, record one minute of the same flight sequence with effects disabled and enabled. Compare all three display modes. Log the 95th and 99th percentile frame times, longest stall, missed frame deadlines and input-to-display delay. Ask learners to identify a crash, follow a landing, and judge the overall trend. Record readability and visual preference separately from timing. Measure button feedback separately from the time to finish a generation. Record the build, display scaling, and actual graphics and training devices for each run.

## Experiments and review cycle

| Experiment | Evidence to bring to Stage 6 |
| --- | --- |
| Python PyTorch versus C++ LibTorch | Same compiled physics and matched CPU workloads. Compare learning curves, time to target, memory, and deployment cost. |
| History, replay, and both | Compare visual preference, comprehension, delays, stutter, and effect on learning. Select the default and document the recent-flight ranking rule separately. |
| Python versus compiled physics | Trace agreement, physics time and total CPU training throughput including data conversion. |
| Qt Quick and alternative renderers | Compare frame times, input latency, display lag, and training throughput using identical flights and window dimensions. Try another toolkit if Qt misses the goals. |
| Realistic 2D, instrumented 2D, and 3D | Compare visual clarity and performance with the same 15 flights. Compare 10 and 20 on the leading options. Favor the clearest view among those with equivalent training speed. |
| Memory and distribution | Measure idle and peak memory, growth across repeated runs, packaged and installed sizes, offline launch time, and cost of bundled dependencies. |
| Optional Stage 6 device trial | Keep CPU as the shipping configuration. If a compatible test backend is available, benchmark CPU and GPU separately in a test build using the same models and workload, including transfers and simultaneous rendering. Otherwise record the gap. |

Calculate display overhead as `100 × (1 − visible steps/s ÷ history-off steps/s)` for matched runs. Report the headless comparison too. Repeat runs to separate measurement noise from consistent losses. Use the 5% display cost threshold to investigate overhead. Rank designs by sustained learning and success at equal time. The 60 FPS target remains provisional.

Keep the [Stage 4 decisions](04-plan-review.md#decision-record) with the plan. At Stage 6, use measured results to decide whether to reopen a requirement. Keep CPU training unless a subsequent decision changes it.

[Six-stage guide](../README.md) · [Orbit example](six-stages-in-practice.md) · [Stage 4 · Critical review of the plan and assumptions](04-plan-review.md)
