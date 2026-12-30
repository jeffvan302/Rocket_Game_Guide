# How seven stages shaped Orbit

**We could define what a successful landing looked like before we knew which neural network would learn fastest.** That gave us enough information to build the simulator, decide what to measure and leave the choice of network open to experiments.

## What each stage changed

| Stage | What we did in Orbit | How it helped later |
| --- | --- | --- |
| [1. Connect to GitHub](01-connect-to-github.md) | Saved the simulator, trainer and session handling in separate commits. | We could compare working versions to narrow down when a bug appeared. |
| [2. Set up the guide](02-set-up-the-guide.md) | Recorded requests and decisions in the [instruction log](README.md). | A new contributor could see why we dropped support for older save formats. |
| [3. Define requirements](03-requirements.md) | Decided to measure how quickly the percentage of safe landings improves. | Counting flights alone could reward a simulator that crashed more quickly. |
| [4. Plan the implementation](04-implementation-plan.md#delivery-sequence) | Divided coding into nine phases with [acceptance checks](04-acceptance-checklist.md). | Testing physics first helped separate flight calculation errors from learning problems. |
| [5. Critically review the plan](05-plan-review.md#critical-findings) | Asked which controller actually earned the best score and what a restart must restore. | We knew what to save before designing the file format. |
| [6. Write the code](06-development.md) | Built the trainer and tested six continuous generations against three, a save and reload, then three more. | We could verify that training continued correctly after reopening a file. |
| [7. Review the code and results](07-code-review.md) | Tested the Windows package and checked how Orbit identified saved winners. | We found a missing library and a bug that could hide a winning controller. |

## Why both reviews mattered

**Stage 5 challenged the order of operations.** Imagine controller A flies 24 times and lands 20 times. Training then changes its weights to create controller B. If we save B alongside the 20 landings, we have credited a controller that never flew those flights. The [plan review](05-plan-review.md) caught this risk in the reference project. Orbit saves A’s weights and input statistics before the update. A [regression test](../../tests/trainer.h) checks that Best still matches A after Current changes.

**Stage 7 challenged the running application.** The [release checks](07-results.md#display-and-packaging) exposed a missing library, `uv.dll`, in the first Windows package. A later [gravity review](07-gravity-review.md#findings-and-fixes) found that changing `8` to `8.0` could hide Best. Orbit used the text of the gravity list to identify a task. It now compares equivalent numeric spellings consistently, including when loading older sessions.

## How planning paid off when the answer was unknown

Would a convolutional neural network (CNN) improve landings? We reused the simulator, command-line trainer and saved controllers across [36 training runs](../../experiments/gravity-results.csv). We added a test for each gravity level. Here are two of the five designs.

| Current controller | Mixed gravity from the start | One gravity first, then mixed |
| --- | ---: | ---: |
| Original dense network | 308 / 960 | 953 / 960 |
| CNN with average pooling and two dense layers | 320 / 960 | 920 / 960 |

Both schedules ran for 150 generations. The second used 80 at gravity 9.5 and 70 at mixed gravity. Totals combine three random seeds, five gravities and 64 repeated starts. Training times varied.

The larger improvement came from changing **when we introduced gravity variation**. We kept Dense as the default and provided the [trained CNN](07-gravity-review.md) as a working example.

**The time saving comes from reuse.** To try the two-stage schedule, we changed a setting and resumed training from a saved session. We could compare results without rewriting the simulator, interface or save system. We didn’t measure developer hours.

## Try the review yourself

1. Save your work, then select **Training → Load trained Gravity CNN**. Select **Best** and note its generation number.
2. In **Physics → Gravity pool**, change only `8` to `8.0`. Predict whether the winner should change, then click **Apply physics**. The supplied example should still show generation 134 as Best.
3. Replace `8.0` with `8.5` and apply again. This is a different training task, so it has no winner yet. Restore the original list and apply it to recover the earlier Best.

For your next feature, write down the outcome you need, the assumption most likely to be wrong and the smallest test that would expose it. Turn that test into a check you can repeat when the project changes.
