# Stage 4 · Critical review of the plan and assumptions

**Iteration 2.** The [critical review of continuous Test, gravity coverage and layout](iteration-2-testing.md#stage-4--critical-review-of-the-plan-and-assumptions) records the [remaining design choices](iteration-2-testing.md#decisions-before-coding). The verdict below applies to the original plan.

**Stage 4 verdict — Both decisions resolved.** The [plan](03-backend-implementation.md) is ready to enter Stage 5, starting with Phase A. The original review findings below explain why the decisions matter. At this point in the first iteration, application tests and benchmarks were still ahead.

**Evidence reviewed** — The [requirements](02-requirements.md), [acceptance checklist](03-acceptance-checklist.md), and guide revision `f7a6987`, compared with the reference trainer at `9a36f08`. Findings about the original code come from reading it. Timing examples are illustrative.

## Critical findings

### 1. High · The highest score can be attached to the wrong model

The reference [collects scores and updates the policy before returning](https://github.com/jeffvan302/ml_rocket_lander/blob/9a36f086a161f904ce572b5d0fdb6e85c180ba0b/rocket_lander/training.py#L696-L733). The caller then [copies the updated weights when those scores win](https://github.com/jeffvan302/ml_rocket_lander/blob/9a36f086a161f904ce572b5d0fdb6e85c180ba0b/rocket_lander/training.py#L547-L570). Even the [input normalization changes during collection](https://github.com/jeffvan302/ml_rocket_lander/blob/9a36f086a161f904ce572b5d0fdb6e85c180ba0b/rocket_lander/training.py#L648-L659). A learner loading the winner may be flying a different controller.

**Decision 1 · A confirmed.** Rank the controller that flew the best complete training generation by landing rate, then mean score. Freeze its weights and input statistics for collection and accumulate new statistics separately. Retain the winning snapshot independently of the updated model. This changes normalization timing, so test early learning against the reference. Independent benchmark evaluations measure learning progress without choosing the saved winner.

Keep a separate, unseen set of flights for final validation. Changing gravity, landing rules, rewards, or spawn ranges creates a new comparison group. Preserve prior winners and settings. Avoid ranking scores from different tasks together.

### 2. High · The live display can become unreadable at the very speed we want

At 150 completions per second, the latest 15 flights span roughly 0.1 seconds. This example follows from capacity divided by completion rate. A renderer cannot promise both an uninterrupted animation for each flight and an always-current window at arbitrary speeds. A separate process also consumes CPU time and memory bandwidth.

**Decision 2 · Both confirmed.** Provide history alone, replay alone, and both together. Keep the replay at human speed, label it, and exclude it from counts. Compare visual appeal, comprehension, input latency, frame stalls, and the effect on training before selecting a default. A possible best-recent-flight metric remains deliberately open.

### 3. High · Faster simulation can hide worse learning

The proposed ten-generation timing run can measure throughput even if neither model ever lands. Matched seeds alone do not guarantee matched starting states when parallel flights finish in a different order. A curriculum or reward change can also inflate scores.

**Before E**, record starting states independently of worker order. Compare physics with fixed actions, then compare training with fresh models at equal step budgets and at equal elapsed time. Use a fixed set of unseen starts, including each configured gravity, and report landing rates by seed and difficulty. Keep all held-out flights out of learning and best-model selection. Compare against the untrained model as well as the original. If all runs score zero, extend the learning trial and report the result as inconclusive until it discriminates. Rank by [learning progress per second](03-backend-implementation.md#learning-progress-per-second). Keep raw throughput diagnostic.

### 4. High · The original plan postpones the riskiest integration

A placeholder window with an idle worker cannot show whether Qt, the CPU learner, and the network graph compete for resources. Phase E also depended on trace capture previously scheduled for G. An offline bundle tested only on the developer PC can hide missing dependencies.

**Change made** — A now exercises a packaged CPU workload and realistic trace traffic. C introduces trace capture and E repeats the test with real training. Try realistic 2D with instrumentation first. Use lightweight comparisons for other art directions before making final assets. The Ryzen/Radeon desktop does not establish performance on integrated graphics. Record the exact second machine and display scale or leave that result open.

### 5. Medium · Saving a model is weaker than resuming training

A matching first prediction cannot prove the next update is correct. The reference [can silently ignore optimizer restore errors](https://github.com/jeffvan302/ml_rocket_lander/blob/9a36f086a161f904ce572b5d0fdb6e85c180ba0b/rocket_lander/training.py#L486-L494). Separate evaluation and training random streams so watching a landing cannot change subsequent training.

**Change made** — D tests an uninterrupted run against a split run on the same build. Save at completed update boundaries, capture random state, and reject incomplete restores explicitly. Keep saved progress intact after a failed load. No mid-flight recovery or legacy import is assumed.

### 6. Medium · A bounded flight buffer does not bound total memory

The original [adds reports containing model snapshots to history](https://github.com/jeffvan302/ml_rocket_lander/blob/9a36f086a161f904ce572b5d0fdb6e85c180ba0b/rocket_lander/training.py#L563-L573). That pattern can retain two sets of weights per generation. Full network drawings can also dominate rendering even with only 15 flights on screen.

**Change made** — Retain compact historical metrics, keep active model snapshots separate, and bound the display queue. Measure process memory over long and repeated runs with the default and larger networks. Account for the expected growth of metric history separately. Never discard a final result or control command to reduce display load.

### 7. Medium · A successful build can still fail as a teaching guide

Starting with packaging, multiple processes, and a GUI can overwhelm a new programmer. Keep engineering order and lesson order distinct. Give learners a first exercise in B that predicts one physics step. By C they should be able to run four games and explain one outcome. Test these instructions from a clean checkout before optimizing. Keep the full beginner walkthrough in I.

## Decision record

| When | Decision or evidence | Current position |
| --- | --- | --- |
| Before A | Can baseline work begin? | Yes. Preserve the confirmed CPU, fresh saves, offline Windows 11 x64, and performance priorities. No stack commitment required. |
| C · Resolved | Which model earns “best”? | The frozen controller that flew the highest-ranked complete training generation. |
| G · Resolved | Which display modes are required? | Selectable history, replay, and combined modes. Compare defaults and highlight selection later. |
| A–E · Experiment | Does C++ improve learning? | Compare Python PyTorch and C++ LibTorch with the same compiled physics. Judge success at equal elapsed time and report improvement per second. |
| During A–I | How much speed can the interface cost? | Use 5% median loss versus the same window with history off as a proposed investigation threshold. Report headless loss too. If loss persists beyond run variability, simplify and retest. This is not a user-approved release limit. |
| During A–I | Which toolkit, hardware floor, package size, and graphics detail are acceptable? | Measure first. Record the lowest tested configuration, integrated graphics coverage, and actual costs. Escalate observed trade-offs instead of promising broad support. |
| At Stage 6 | Do the measurements support another iteration? | Recheck assumptions against the evidence. Keep any neural GPU comparison isolated from the CPU release. |

## What to report at both reviews

Lead with the finding that matters most to the user. For each significant finding, explain what you observed, what remains uncertain, why it matters, and what you recommend. Include the trade-off and a way to check whether the recommendation works. If the evidence supports keeping the current approach, say why.

**Checkpoint** — Both choices are recorded in [instruction 012](README.md). Carry unresolved measurements into [Stage 6](06-code-review.md).

[Six-stage guide](../README.md) · [Orbit example](six-stages-in-practice.md) · [Stage 5 · Implement the plan](05-implement-the-plan.md)
