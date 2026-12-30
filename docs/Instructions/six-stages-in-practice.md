# How six stages shaped Orbit

**We could define what a successful landing looked like before we knew which neural network would learn fastest.** That gave us enough information to build the simulator, decide what to measure and leave the choice of network open to experiments.

Use the [six-stage guide](../README.md) for your own project. Here we apply it twice. The first iteration gave us a working simulator. The second let a learner test a trained controller without changing it.

## Iteration 1 · Build Orbit

| Stage | What we did in Orbit | How it helped later |
| --- | --- | --- |
| [1. Connect to GitHub](01-connect-to-github.md) | Saved the simulator, trainer and session handling in separate commits. | We could compare working versions to narrow down when a bug appeared. |
| [2. Define requirements](02-requirements.md) | Decided to measure how quickly the percentage of safe landings improves. | Counting flights alone could reward a simulator that crashed more quickly. |
| [3. Backend implementation](03-backend-implementation.md#delivery-sequence) | Divided coding into nine phases with [acceptance checks](03-acceptance-checklist.md). | Testing physics first helped separate flight calculation errors from learning problems. |
| [4. Critical review of the plan and assumptions](04-plan-review.md#critical-findings) | Asked which controller actually earned the best score and what a restart must restore. | We knew what to save before designing the file format. |
| [5. Implement the plan](05-implement-the-plan.md) | Built the trainer and tested six continuous generations against three, a save and reload, then three more. | We could verify that training continued correctly after reopening a file. |
| [6. Code Review - Be Critical / Bug fixes](06-code-review.md) | Tested the Windows package and checked how Orbit identified saved winners. | We found a missing library and a bug that could hide a winning controller. |

## Iteration 2 · Add continuous testing

A learner wanted to find out how often the same controller could land under different gravity levels. **Resume training** would change the very controller being measured. We kept the repository, simulator and saved sessions and went back to Stage 2.

| Stage | What changed this time | What we could check |
| --- | --- | --- |
| [2. Define requirements](02-requirements.md#iteration-2-testing-options) | Add continuous Test, faster playback, separate charts and a wider network panel. Preserve training and the existing fixed comparison. | Replay one descent twice. It must count as exactly one completed flight. |
| [3. Backend implementation](iteration-2-testing.md#delivery-sequence) | Plan a worker that copies the chosen controller and its input statistics. Give it its own random stream and let the display read completed results. | The simulator can run many flights while one recording plays. |
| [4. Critical review of the plan and assumptions](iteration-2-testing.md#implementation-readiness) | Challenge the assumption that freezing weights protects the whole session. Decide how to count a partly finished batch. | With 194 finishes across three gravities, show 194 in the totals and 192 at the last balanced graph point. |
| [5. Implement the plan](iteration-2-testing.md#stage-5--implement-the-plan) | Build Test, independent playback speeds and the two charts. Compare two copies of the same session. | The next training update matches whether or not the learner ran Test first. |
| [6. Code Review - Be Critical / Bug fixes](iteration-2-testing.md#verifying-the-four-fixes) | Reproduce four failures, fix them and add checks to the Windows release tests. | A missing model stops the benchmark. Turning Test visuals off preserves all 15 training paths. Invalid options fail early. A stale screenshot cannot pass a release check. |

**What did we reuse?** The original save and resume checks gave us a way to prove that Test left learning unchanged. The second iteration added a branch that ran Test before resuming. We could check the new feature without inventing another way to compare controllers.

## Why both reviews mattered

**Stage 4 challenged the order of operations.** Imagine controller A flies 24 times and lands 20 times. Training then changes its weights to create controller B. If we save B alongside the 20 landings, we have credited a controller that never flew those flights. The [plan review](04-plan-review.md) caught this risk in the reference project. Orbit saves A’s weights and input statistics before the update. A [regression test](../../tests/trainer.h) checks that Best still matches A after Current changes.

**Stage 6 challenged the running application.** The [release checks](06-results.md#display-and-packaging) exposed a missing library, `uv.dll`, in the first Windows package. A later [gravity review](06-gravity-review.md#findings-and-fixes) found that changing `8` to `8.0` could hide Best. Orbit used the text of the gravity list to identify a task. It now compares equivalent numeric spellings consistently, including when loading older sessions.

## How planning paid off when the answer was unknown

Would a convolutional neural network (CNN) improve landings? We reused the simulator, command-line trainer and saved controllers across [36 training runs](../../experiments/gravity-results.csv). We added a test for each gravity level. Here are two of the five designs.

| Current controller | Mixed gravity from the start | One gravity first, then mixed |
| --- | ---: | ---: |
| Original dense network | 308 / 960 | 953 / 960 |
| CNN with average pooling and two dense layers | 320 / 960 | 920 / 960 |

Both schedules ran for 150 generations. The second used 80 at gravity 9.5 and 70 at mixed gravity. Totals combine three random seeds, five gravities and 64 repeated starts. Training times varied.

The larger improvement came from changing **when we introduced gravity variation**. We kept Dense as the default and provided the [trained CNN](06-gravity-review.md) as a working example.

**The time saving comes from reuse.** To try the two-stage schedule, we changed a setting and resumed training from a saved session. We could compare results without rewriting the simulator, interface or save system. We didn’t measure developer hours.

## Try the review yourself

1. Save your work, then select **Training → Load trained Gravity CNN**. Select **Best** and note its generation number.
2. In **Physics → Gravity pool**, change only `8` to `8.0`. Predict whether the winner should change, then click **Apply physics**. The supplied example should still show generation 134 as Best.
3. Replace `8.0` with `8.5` and apply again. This is a different training task, so it has no winner yet. Restore the original list and apply it to recover the earlier Best.

For your next feature, write down the outcome you need, the assumption most likely to be wrong and the smallest test that would expose it. Turn that test into a check you can repeat when the project changes.

## Programming exercises in Orbit

The [Rocket Lander requirements](02-requirements.md) led to a C++ and Qt Quick application with a CPU LibTorch trainer.

| Lesson | Programming idea | Experiment |
| --- | --- | --- |
| Make the rocket move | Variables, functions, and loops | Track height and speed. Predict what happens after one step with the engine off, then check your prediction. |
| Judge a landing | Conditions and tests | Change touchdown speed or angle and check when a landing becomes a crash. |
| Reward a flight | Functions and data | Change one reward and observe how it affects the score for the same flight. |
| Train a pilot | Reinforcement learning | Train over batches of flights and watch the network learn to control throttle and steering. |
| Read flight history | Rolling windows and visualization | Watch the last 15 flights fade as new ones arrive. Compare what you see with the landing rate for the whole generation. |
| Compare pilots | Evaluation and debugging | Run the current and best models from the same starting conditions. Does a higher score always mean more safe landings? |

For more practice, try the [network designer](05-part-2-network-design.md) and [Gravity CNN experiment](06-gravity-review.md). The [numbered project log](README.md) records how the requests evolved.

![Orbit showing recent flight paths and a replay](../orbit.png)
