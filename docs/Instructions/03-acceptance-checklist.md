# Stage 3 · Acceptance checklist

**Iteration 2 supplement.** Use the [proposed acceptance checks for I2-01 through I2-06](iteration-2-testing.md#acceptance-checks) alongside this checklist. See the [measured results](iteration-2-testing.md#stage-6--code-review---be-critical--bug-fixes) and [follow-up regression checks](iteration-2-testing.md#verifying-the-four-fixes) for completed checks and remaining limitations.

Return to the [implementation plan](03-backend-implementation.md). This checklist covers [reference revision 9a36f08](https://github.com/jeffvan302/ml_rocket_lander/blob/9a36f086a161f904ce572b5d0fdb6e85c180ba0b/project_requirements.md). The original item numbers and the new guide's R01–R10 identifiers are separate.

**First build reviewed.** See the [verification report](06-results.md) for executed tests, partial coverage, and remaining gaps. The list below defines the checks to repeat. The phase identifies where the check starts. Repeat integrated checks on the packaged build. For every result, record the build revision, setup, expected and observed behavior, pass/fail/blocked status, and a link to evidence. A blocked check stays open. Record an agreed replacement for any changed technology constraint.

## Guide and Windows goals

| Goal | Phase | Evidence to collect |
| --- | --- | --- |
| R01 | I | A beginner can explain a flight step and change one parameter using the guide. |
| R02 | C–I | Predict the effect of a reward change and compare score and landing rate over matched runs. |
| R03 | A–I | Reproduce setup, training, and resume from the documented commands and Git revisions. |
| R04 | A, I | Launch both modes offline on clean Windows 11 x64 with no separate runtime or network downloads. Check integrated graphics. |
| R05 | A–I | Verify the rebuild uses no original implementation or trained weights. Account for all 53 reference items, including the explicit changes to 39 and 48. |
| R06 | E, I | Compare landing rates at equal elapsed time, percentage-point gains per second and time to sustained success. Include baseline success, failures to reach target, and run variability. |
| R07 | G–I | Capture frame times, input latency, resize behavior, and readable playback with effects enabled. |
| R08 | D, I | Start with fresh weights and round-trip a new session. Reject legacy formats without changing active state. |
| R09 | C, I | Verify CPU inference, evaluation and updates even on a GPU-capable machine. Repeat without GPU compute packages. |
| R10 | G, H | Complete the live history checks below and report the cost of the display relative to both headless and history-off runs. |

## Live history checks

Use the [recent flight display design](03-backend-implementation.md#recent-flight-display). These test cases assume the proposed 15-flight capacity.

- [ ] After 5 generations of 10 flights, verify IDs 36–50 in completion order, including the final five from generation 4. Confirm 50 is brightest, older flights are progressively fainter, and 35 is gone. Repeat at capacities 10 and 20.
- [ ] Complete several parallel flights out of launch order. Check that their paths and final poses match recorded coordinates and their own outcomes. Distinguish all four results even without color. Additional PPO passes must leave the count unchanged.
- [ ] Simulate a slow renderer, minimize the window, then restore it. Verify bounded memory, no backlog of obsolete frames, recovery to the latest window, and no lost training results.
- [ ] Replay a mixed sequence with a known landing count. Validate the visible denominator before the window fills, along with separate full-generation, partial-generation, and evaluation totals.
- [ ] Pause, inspect the final snapshot, evaluate either model, then resume. Confirm evaluation contributes no training traces. Restart and load another session while stale updates are pending. Check that old traces do not reappear.
- [ ] With fixed CPU inputs and seeds, compare training with capture off, capture only, and the full display. Compare actions, rewards, model updates, and outcomes within declared tolerances. Include the cost of simultaneous completions and a long run for memory growth.

## Stage 4 review checks

These supplement the 53 reference items. Apply the [confirmed choices](04-plan-review.md#decision-record) to the following tests.

- [ ] **A, E, G · Load.** Stress the display with simultaneous completions and a deliberately slow consumer. Confirm the latest window recovers, controls still work, and a separate replay never changes counts. Compare overhead with history off and with headless training.
- [ ] **A, E · C++ comparison.** Verify a Release CPU LibTorch trial starts on clean Windows 11 x64 without Python. Compare fixed-batch predictions, losses, gradients, and one update with Python PyTorch before timing full training with identical physics.
- [ ] **G, H · Display choice.** Switch among history, replay, both, and off mid-run. Confirm counts, training randomness, and controller selection stay unchanged. Finish a replay after its trace ages out. Compare frame stalls, latency, learner comprehension and preference using the same recorded flights.
- [ ] **G · Highlight experiment.** When a rule is selected, test ties, an empty window, all crashes, and an expired winner. Choose only from the latest window at selection time. Label the highlight and keep true landing rates visible.
- [ ] **C · Attribution.** Force an update that changes the controller's outputs. Use a fixture where the pre-update and post-update models rank differently. Verify the winning weights and normalization match the pre-update snapshot after another update and save/reload. Confirm the current model advances and an exact tie leaves the incumbent intact. Verify that a change to gravity or rewards preserves earlier winners without mixing rankings.
- [ ] **C · Learning math.** Check a two-step flight with rewards 1 and 2, zero value estimates, discount 0.5, and advantage decay 1. Before normalization, expect advantages 2 and 2. Confirm a following flight cannot affect them. Test single-step batches for finite updates and check the probability ratio is one before the first update on unchanged inputs and sampled actions.
- [ ] **D · Continuity.** Compare six generations with a three-plus-three restart. Insert evaluation between runs. Verify the next starts, optimizer state, updates, metrics, and best selection within predeclared tolerances. A corrupt optimizer state must leave the running session intact.
- [ ] **E · Learning quality.** Compare against untrained and reference controllers using reserved starts at equal step and time budgets. Confirm that an implementation completing more flights but landing less successfully at equal time cannot win. Report results by seed and gravity. Escalate inconclusive or degraded results.
- [ ] **G, I · Memory.** Compare process memory and save size at 10, 100, and 1,000 generations and after repeated session resets. Account for history growth. Check that model copies and queued traces do not accumulate per generation.
- [ ] **B, C, I · Teaching.** Verify a clean checkout can reproduce one predicted step and the four-game lesson before the final walkthrough.

## Reference checks

| Item | Phase | Expected evidence |
| --- | --- | --- |
| 1 | A | Launch the Windows build as a standard user without a separate Python installation. Record the replacement for the original development entry point. |
| 2 | F | Exercise default startup, explicit GUI startup, GUI load, headless training, headless resume, and smoke mode. Check seed, save, load, game, and generation arguments and errors. |
| 3 | A | Install pinned dependencies in a clean development environment and reproduce the build from the documented commands. |
| 4 | A | Record the chosen runtime and PyTorch versions. Verify a CPU training step. Document any change from the reference Python 3.12 environment. |
| 5 | A | Open the replacement desktop toolkit on Windows. Exercise drawing, controls, resizing, and shutdown. Record the deliberate change from Tkinter. |
| 6 | B | Verify the simulator, settings validation, and learner can run without importing desktop widgets. Keep drawing independent of editing controls. |
| 7 | C | Run isolated command-line tests for environment, model, and training components, including their imports without a display. |
| 8 | B | Replay free flight and a powered descent in the custom environment. Check positions and velocities against recorded traces. |
| 9 | B | Sample seeded starts across position, height, velocity, and angle. Compare their spread with the baseline and replay known recoverable starts. |
| 10 | B | Sweep throttle and steering from one limit through intermediate values to the other. Check thrust, rotation, and fuel effects. |
| 11 | C | Check two continuous actor actions and one critic value per sample. Verify both models update and losses stay finite. |
| 12 | C | Run several simultaneous flights of unequal length. Verify that observations, actions, and rewards stay with the correct flight after others end. |
| 13 | C | Compare normalized values for identical observations in training and playback. Evaluation must leave the learned statistics unchanged. |
| 14 | C | Request pause and stop separately mid-generation. Verify pause finishes the generation and stop finishes only already active episodes. |
| 15 | C | Give a partial generation a higher score and landing rate. Verify the best weights, metrics, and normalization stay unchanged. |
| 16 | C | Train past an earlier peak and confirm distinct current and best snapshots remain selectable. |
| 17 | C | Rank controlled results by landing rate first. Use mean score to break ties and verify that a high score cannot override a lower landing rate. |
| 18 | D | Open a saved session, resume for one more generation, and verify that its history continues. |
| 19 | D | Compare both sets of weights and normalizers, available optimizer state, history, best metrics, and interface settings before and after loading. |
| 20 | D | Resume separately after changing physics, a reward, and a penalty. Use an unchanged architecture. |
| 21 | D | Check the first resumed step uses the new settings and loaded current model, even if the best model was last displayed. |
| 22 | G | Watch multiple automatic flights while paused and after training. Verify that selecting another model changes the policy used for playback. |
| 23 | F | Resize the window and right panel. Keep controls on the left, flight above charts in the center, and network on the right. |
| 24 | F | Reach every session, model, PPO, layer, physics, landing, and scoring control with vertical scrolling alone, including compact mode. |
| 25 | F | Use the start, resume, pause, and stop buttons. Verify pending and completed states correspond to worker events. |
| 26 | F | Switch between current and best, save, and reload. Verify the selected model and settings reach playback and the network view. |
| 27 | F | Add and remove layers, edit widths and individual activations, and change the output activation. Check the resulting model shape. |
| 28 | C | Verify default hidden widths 8, 40, 8 with ReLU and a tanh actor output. |
| 29 | F | Change each of the 13 PPO controls in reference item 29 independently. Verify the worker receives each value and the session restores it. |
| 30 | F | Exercise every physics and landing field in item 30, including world size, timing, forces, fuel, rotation, geometry, limits, and spawn ranges. |
| 31 | F | Apply physics during evaluation and observe the new values without restarting the app. |
| 32 | D | For compatible edits, compare both models, optimizer, normalization, and history immediately before and after applying settings. |
| 33 | F | Toggle between fixed and pooled gravity. Confirm the correct input is active and accepts the configured list. |
| 34 | B | For training and evaluation, sample new flights with multiple gravity values. Check gravity stays fixed per flight and belongs to the configured set. |
| 35 | F | Edit each of the 19 rewards and penalties in item 35. Use a flight that triggers the term, isolate its score contribution, and verify persistence. |
| 36 | B | Reject reversed spawn bounds, invalid positive quantities, bad gravity lists, oversized pads, invalid landing limits, and unsupported activations before training. |
| 37 | F | Show a blocking error and a warning separately. Only the error prevents a run. Repeat from the command line. |
| 38 | H | Inspect the rocket, thrust, pad, trail, telemetry, session state, and active gravity in a recorded flight across window sizes. |
| 39 | G | **Replaced by R10.** Show recent actual flights during training. Verify charts and actor view still refresh each generation. |
| 40 | G | Compare landing rate, best score, and mean score for each plotted generation against stored history. |
| 41 | G | Count the input, hidden, and output nodes in the actor view for the default model and a larger custom model. |
| 42 | G | Show fixed weights of different magnitudes. Check that stronger connections are visibly emphasized. |
| 43 | G | Measure idle redraws and resize cost with a large network. Confirm unchanged layouts are reused. |
| 44 | G | Complete a generation, switch models, load a session, and resize separately. Verify the actor display refreshes in each case. |
| 45 | B | Compare all 13 observation components and their order with a known reference flight, including angles, fuel, step count, velocities, and pad-relative distances. |
| 46 | D | Round-trip both models, optimizer when available, complete settings, history, best metrics, both normalization states, and metadata. |
| 47 | D | Check schema, timestamp, generation count, total flights and steps, best metrics, latest and best summaries, and resume capability against the run. |
| 48 | D | **Retired by R08.** No legacy compatibility. Reject an unsupported format clearly and retain the active session. |
| 49 | I | Run automated tests covering observations, flight steps, pooled gravity, short training, checkpoint round-trip, invalid settings, and resumed training. |
| 50 | I | Run the four release checks below and retain command output, status, and the saved session used for resume. |
| 51 | G | Keep the previous terminal result visible throughout the next flight until that flight ends. |
| 52 | G | Force a landing, crash, offscreen loss, and timeout. Check that each has a distinct visible result. |
| 53 | G | Replay a known sequence of outcomes. Verify each increments exactly one counter and that a new watch session starts with fresh totals. |

## Release checks for item 50

Use the final executable name and test runner chosen during implementation. Record exact commands in the learner guide once they work.

1. Run the built-in smoke test and require a successful exit.
2. Run the complete automated test suite and investigate failed or skipped cases.
3. Train headlessly for one generation of four games, save to a new session, and verify the output file.
4. Load that same file into a fresh process and train for one additional generation of two games. Verify the original history remains and the new results were appended.

**Review handoff** — Attach the results and benchmark data to [Stage 6](06-code-review.md). Report known differences, unsupported configurations, and remaining risks separately from passed checks.
