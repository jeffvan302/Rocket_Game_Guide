# Stage 04 · Implementation plan

**Recommendation for review** — Use Qt Quick for the Windows interface, QML for layout and animation, PySide6 to connect it to Python, and a separate PyTorch process for training. Start with CPU simulation and GPU graphics. Choose the training device by measurement.

The application spends much of its time showing controls, charts, and a neural network. During training the rocket animation pauses. A fast renderer improves playback and interaction, while faster simulation increases the number of flights the model can learn from.

## Compare the platforms

Keep the PyTorch trainer common to all four options so each must support the [same features and saved sessions](03-requirements.md).

| Windows interface | Graphics and tools | Trade-off for this project |
| --- | --- | --- |
| **Python + Qt Quick** | [PySide6](https://doc.qt.io/qtforpython-6/PySide6/QtQuick/index.html) connects to a scene rendered through [Direct3D 11 by default on Windows](https://doc.qt.io/qt-6/windows-graphics.html). | Suits a trainer with many controls and keeps programming lessons in Python. Learners also need QML. Packaging Qt and PyTorch could still be sizable. |
| **C# + WinUI 3 + Win2D** | [Win2D](https://learn.microsoft.com/en-us/windows/apps/develop/win2d/) provides GPU drawing for games and charts. | Strong Windows alternative if Qt misses the graphics targets. Adds C# and communication between two languages. |
| **Godot + GDScript** | A [dedicated 2D engine](https://docs.godotengine.org/en/stable/tutorials/2d/introduction_to_2d.html) and visual scene editor suit sprite and effects work. | Best alternative if visual editing becomes central. Keep the training simulator independent of the editor and game loop. |
| **Unreal Engine + C++ or Blueprints** | [Paper 2D](https://dev.epicgames.com/documentation/unreal-engine/2d-in-unreal-engine) supports sprites and mixed 2D/3D scenes. | The extra engine and build workflow offer little benefit for a single 2D flight view. Revisit if the project moves to 3D. |

## Delivery sequence

We are still planning. Resolve the [user decisions below](#decisions-for-the-project-owner) and complete the [Stage 05 review](05-plan-review.md) before writing application code. The letters A–I identify work within Stage 06. They do not add stages to the guide.

Use the [acceptance checklist](04-acceptance-checklist.md) alongside this plan. It assigns each original requirement to a phase and describes how to verify it. The checks are planned, not executed.

### A · Establish the baseline and prove the Windows setup

- Pin the [original project](https://github.com/jeffvan302/ml_rocket_lander/tree/9a36f086a161f904ce572b5d0fdb6e85c180ba0b) and record the Windows build, drivers, dependency versions, device, thread count, seeds, and settings. Run its tests and preserve failures separately from expected behavior.
- Capture one successful flight and the three failure outcomes. Save starting states, actions, observations, scores, and terminal results. Keep copies of trusted current and older sessions for compatibility tests. Preserve the originals.
- Package a minimal window with a moving placeholder, a chart, a representative network, and a separate worker. Check cold launch, idle memory, package size, resizing, and clean shutdown on the proposed Windows target before investing in the full UI.

**Exit check** — A second checkout can reproduce the baseline. The packaged sample runs without a separate Python install. If packaging or rendering fails, compare the smallest failing example with Win2D or Godot before changing platforms.

### B · Build the simulator and shared settings

- Separate settings, validation, flight physics, scoring, and observation generation from the interface. Use a fixed simulation time step. Document units, signs, action limits, input order, and how each reward contributes to a score.
- Test seeded starts, gravity selection, fuel depletion, pad boundaries, angle and velocity limits, and simultaneous end conditions. Compare traces step by step against A and investigate the first divergence.

**Exit check** — Replaying the four traces without graphics reproduces each outcome. Set numerical tolerances before comparing results. Explain any intentional difference. Repeat at different rendering speeds in H.

### C · Train from the command line

- Implement actor and critic, observation normalization, batched flight collection, advantage calculation, and PPO updates. Let learners inspect a single flight before batching it with others.
- Keep model selection and generation history independent of the UI. Define start, pause, resume, stop, finish, and failure transitions. Record what happens when a stop arrives during collection or an update.
- Probe available devices and report selection or CPU fallback. Run one generation with four games, then a longer seeded run. Check finite losses, changing weights, and counts of completed games.

**Exit check** — A command-line run needs no display. Pausing completes the generation. Stopping starts no new flights and cannot promote a partial generation.

### D · Protect saved work

- Read trusted reference sessions, validate the schema and network dimensions before changing live state, and distinguish full resume from playback-only data. Match each model to its own normalization statistics.
- Save to a temporary file, verify it, then replace the destination. Test cancellation, a truncated file, an unsupported version, and a failed write. Keep the last valid session usable.
- Change gravity and rewards independently, then resume. For incompatible network edits, explain the reset and offer to save or cancel first.

**Exit check** — Reload a new session and a trusted existing one, compare predictions on fixed inputs, and run another generation. Confirm that history grows and the current model continues training even if the best model was displayed.

### E · Optimize the measured bottleneck

- The [original loop](https://github.com/jeffvan302/ml_rocket_lander/blob/9a36f086a161f904ce572b5d0fdb6e85c180ba0b/rocket_lander/training.py#L643-L694) batches decisions but advances flights individually. Measure physics, normalization, model inference, device transfers, and PPO updates separately.
- Compare CPU and supported accelerators, then change one variable at a time. Try array-based physics if stepping dominates. Consider compiled code only after checking the simpler approach. Repeat B–D after each change.

**Exit check** — Publish the before-and-after measurements, including unsuccessful experiments. Keep an optimization only if the gain repeats without breaking flight behavior, learning quality, or saved sessions.

### F · Connect the desktop controls and worker

- Build the adaptive three-panel window and bind every setting to the same validation rules as the command line. Enable actions according to the session state.
- Send commands to the worker with a session ID. Acknowledge requests immediately and report completion separately. Limit queued updates, reject stale messages, and keep final results even when intermediate updates are skipped.
- Test rapid clicks, repeated sessions, loading after a run, closing during training, and a worker failure. Show recovery instructions, keep saved work intact, and ensure no worker is left running.

**Exit check** — A learner can configure, train, pause, save, reload, resume, and stop entirely from the desktop. Match a seeded command-line run and verify that the window responds throughout.

### G · Display and explain the trained policy

- Pause rocket animation during training. Update metrics, charts, and the network after every generation. Cache layout and redraw only changed content. Compare large and default networks.
- During playback, use the selected model and its normalization state. Show its telemetry, last outcome, and running counts. Test switching models, loading a session, and resizing while a flight is in progress.

**Exit check** — Compare displayed scores, network weights, and outcomes against recorded data. Verify that evaluation leaves the training history, weights, and normalization unchanged.

### H · Finish the artwork and check responsiveness

- Add the [art layers](#rocket-art-and-effects) individually. Keep editable source art and document export sizes, pivots, and asset origins. Add a reduced-effects option if profiling shows a need.
- Verify a clean first run on integrated graphics if included in the agreed target. Keep the controls and telemetry usable if advanced effects are disabled.
- Compare identical recorded flights at different frame rates, DPI settings, and window sizes. Check text contrast, keyboard navigation, and whether a learner can read the touchdown result at a glance.

**Exit check** — Effects leave the physics trace unchanged. Record frame times with each layer on and off and demonstrate the controls on the smallest agreed display.

### I · Package, teach, and hand off to review

- Build the chosen Windows distribution, document dependencies and notices, and test first launch, relaunch, writable save locations, spaces in paths, missing accelerator support, and normal shutdown under a standard user account.
- Run every [acceptance check](04-acceptance-checklist.md) on the release candidate. Repeat the benchmarks below. Distinguish failures from tests that could not run.
- Have a learner follow the guide from a fresh checkout through training and resumed playback. Fix missing steps, record remaining risks, and give [Stage 07](07-code-review.md) the revision, reports, and reproducible failure cases.

**Exit check** — Every requirement has a recorded result or an explicit gap. Development remains open until the final review and required fixes are complete.

**At the end of each phase**, update the lesson with the concept, exact PowerShell commands, expected output, a common mistake, and a recovery step. Run relevant regression checks, commit the work, push to GitHub, and record the revision so learners can return to it.

## Rocket art and effects

- Draw an original high-resolution rocket with a clear nose, contrasting fins, and visible landing legs. Export a transparent body sprite and rotate it around the simulated center of mass. Keep the collision shape independent of the artwork.
- Anchor a separate animated exhaust sprite at the nozzle. Use throttle for flame length and gimbal angle for direction. Pack animation frames into a [sprite sheet](https://doc.qt.io/qt-6/qml-qtquick-sprite.html).
- Build the sky and terrain as separate background layers. Keep the pad distinct from the ground, and scale the scene with the window without stretching the rocket.
- Add a short fading trail, a pad shadow, and a small burst of dust at touchdown. Cap particle counts and compare playback with effects on and off. Keep the pad edges and telemetry readable at the smallest supported window size.

## Proposed performance checks

The first test machine runs Windows 11 Pro with a Ryzen 9 5900X and Radeon RX 6700 XT. These targets apply to this machine. No benchmarks have run yet.

| Question | How to test it |
| --- | --- |
| Does training improve? | Compare five runs after warm-up per version with the same seeds, settings, and workload. Aim for twice the original median simulation steps per second. Also report games per second, landing rate, and mean score so quicker crashes cannot masquerade as improvement. |
| Does the GPU help training? | Compare end-to-end CPU and available GPU runs with the default 8–40–8 network and a larger one. Include data transfers. If no compatible training backend is available, record that limitation and use CPU training. |
| Does playback stay smooth? | Target 60 frames per second at 1920 × 1080. Aim for 95% of frames within 16.7 ms with effects, charts, and network visible. Check resizing and larger networks separately. |
| Does it feel lightweight? | Measure installed size, cold launch time, and idle memory against the original. During training, aim for visible button feedback within 100 ms even when a pause must wait for a generation to finish. |

### Make the comparison reproducible

Use the same recorded actions for physics timing and the same initial weights for trainer comparisons. As a starting workload, use five seeds (11–15), one warm-up generation excluded from timing, and ten measured generations of 32 games per seed. Test both the default model and a 64–64 model. Compare the original and candidate on the same device first. Run headless and with the window open to separate the interface cost. Record raw timings and variability alongside medians.

Compare models on a shared set of unseen starting conditions. Report crashes, offscreen losses, and timeouts as well as landings. Investigate any drop in landing rate before claiming a speed improvement. A short benchmark cannot establish long-term learning quality.

For playback, record one minute of the same flight sequence with effects disabled and enabled. Log the slowest frames as well as the 95th percentile. Measure button feedback separately from the time to finish a generation. Record the build, display scaling, and actual graphics and training devices for each run.

## Decisions for the project owner

These are proposed defaults. Record changes in the [instruction log](README.md) before the plan review.

| ID | Question | Recommended starting point | Why it matters |
| --- | --- | --- | --- |
| D1 | Should learners rebuild the core or adapt the existing implementation? | Rebuild it in small lessons and use the original as a reference for tests. | Reusing the trainer is quicker but gives learners fewer opportunities to implement PPO. |
| D2 | Which Windows machines must the first release support? | Windows 11 x64, including laptops with integrated graphics. Use the development PC for speed targets. | Additional Windows versions, Arm devices, or minimum hardware change packaging and testing. |
| D3 | Must first launch work offline? | Offer a self-contained Windows folder with a launcher. | An offline download is larger. A smaller bootstrapper needs network access on first use. |
| D4 | Should new saves also open in the original application? | Import and resume existing compatible sessions. Let the new application use its own versioned format for new saves. | Two-way compatibility adds export tests and limits format changes. |
| D5 | If speed conflicts with teaching clarity, which wins? | Keep the readable implementation and treat twice the training speed as a stretch goal. | A mandatory speed target could justify a second implementation in compiled code. |
| D6 | Which art direction should guide the sprites? | A detailed 2D side view with a realistic rocket and restrained effects. | A stylized look or 3D direction changes the art workflow. The final sprite design can wait until H. |

**Questions for measurement** — Stage 06 will determine the faster training device, whether compiled physics is worth maintaining, and whether Qt meets the graphics and packaging goals. The first comparison keeps PyTorch constant. This reduces migration risk but does not establish that PyTorch is the smallest or fastest possible runtime.

**Next — [Stage 05](05-plan-review.md).** Challenge the proposed stack, the packaging cost, and the performance targets before coding. Decide which measurements would justify switching platforms.
