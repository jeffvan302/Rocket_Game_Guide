# Stage 6 · Gravity CNN review

**Recommendation.** Use the trained Gravity CNN to explore convolution and retention. Keep Dense as the default. The training sequence mattered more than adding another layer in this comparison. Both architectures benefited from practicing at a single gravity first.

## Try it in Orbit 1.3

1. Save any previous session and click **Training → Load trained Gravity CNN**. Orbit includes the [seed 7 session](../../examples/Gravity-CNN.orbit). Opening it also runs a gravity test.
2. Under **Physics**, compare Current and Best. Each column counts safe landings from the same 64 starts per gravity. The test uses the active weights, their own normalization statistics and deterministic controls. The training rate above the simulator includes exploratory actions, so it can be lower.
3. Change the **Gravity test** list to `6.8, 8, 9.5, 10.5, 12` and select **Test gravity levels**. This test accepts up to twelve comma-separated levels and leaves the session unchanged. A dash means there is no winner for the training task yet.
4. Save a separate copy. To teach a new level, put `6.8, 8, 9.5, 10.5` in **Gravity pool** and apply physics. A different pool starts a separate Best comparison. Current keeps the learned weights. Set 40 additional generations and resume. Repeat the same test after training.
5. Compare with a second copy trained at 10.5 alone. Look for older skills getting worse. Select Best to inspect it. Resume always updates Current.

![The trained Gravity CNN and per-gravity scores](../gravity-test.png)

## Build the network from scratch

Start with fresh default settings. Choose **Design → Gravity CNN** and **Build new network**. This copies the architecture only. Use seed 7, 24 flights per generation, Tanh outputs and the default optimizer. Leave the gravity pool off and train **80 generations at 9.5**. Then enable **6.8, 8, 9.5**, apply physics and **resume for 70 generations**. Keep the same session between stages.

| Step | Transformation | Actor parameters |
| --- | --- | ---: |
| Input | 13 scaled and normalized flight observations | 0 |
| Conv 1D | 4 filters, kernel 3, stride 1, ReLU → 4 × 11 | 16 |
| Average pool | Window 2, stride 2 → 4 × 5 | 0 |
| Dense | Flatten 20 values → 24 ReLU nodes | 504 |
| Dense | 24 → 8 Tanh nodes | 200 |
| Output | 8 → 2 Tanh commands | 18 |

The actor has 738 learned weights and biases. The critic learns separately. The dense layers can combine distant features after convolution. These 13 sensors have no natural spatial ordering. Pooling drops the last unpaired position in each channel, so the distance input at position 13 has no direct path through this preset. The actor still receives height and horizontal offset. The no-pooling variant tests the cost of that compression.

## Findings and fixes

1. **High impact · Mixed scores hid failures.** The original evaluator randomly drew one gravity per start and combined the results. The new [evaluator](../../src/trainer.h) repeats each start at every test gravity, preserves the active task's winner, and reports Current and Best separately. The [desktop test](../../src/desk.h) runs a temporary snapshot in a separate process. Starting another session or applying settings clears stale results.
2. **High impact · A successful architecture can still fail to train.** With mixed gravity from the start, two of three seeds for the selected architecture scored zero. A warm-up improved the comparison. On an additional seed, 37, both controllers still scored zero after 150 generations. Extending that run to 300 generations brought Current to 1,239/1,280 and Best to 1,245/1,280 on the five main levels. Keep a working checkpoint before changing settings.
3. **Medium impact · Formatting could hide Best.** A space or a trailing zero in the gravity list changed the lookup key. [Settings](../../src/settings.h) now treat equivalent numeric spellings alike. [Loading](../../src/storage.h) also merges equivalent older keys using landing rate and mean score. Order and duplicate entries remain significant for reproducible sampling.
4. **Medium impact · Generalization has limits.** [Flight observations](../../src/flight.h) do not include an explicit gravity reading. Gravity affects motion and velocity scaling. The controller is feed-forward and learns shared behavior across situations. It has no separate learned memory for each gravity. Stored winners are for entire tasks. Testing a new level uses the same model across that list.
5. **Validation.** The CSV reader rejects invalid numbers and bounds the row count. The regression suite checks unchanged session state, missing winners, reloading, repeated gravity scores, pool changes, and compatibility with older keys. Desktop tests exercise the example button, score table and packaged worker. Hardware portability and long-duration training remain open as in the [original review](06-results.md).

## Architecture and training tests

The main comparison used seeds 7, 17 and 27. Each seed had 24 flights per generation for 150 generations. All rows use the same 64 evaluation starts at 6.8, 7.4, 8, 8.75 and 9.5. The two intermediate levels 7.4 and 8.75 were absent from training. Each total is out of 960 attempts, reusing the starts across seeds and gravities.

| Architecture | Mixed from start, Current | 80 + 70, Current | 80 + 70, Best |
| --- | ---: | ---: | ---: |
| Dense 8–40–8 | 308 | 953 | 949 |
| Original CNN, max pool, Dense 16 | 627 | 641 | 642 |
| CNN, max pool, Dense 24–8 | 43 | 692 | 764 |
| CNN, no pooling, Dense 24–8 | 320 | 784 | 897 |
| **CNN, average pool, Dense 24–8** | **320** | **920** | **950** |

Among the CNNs, average pooling gave the strongest two-stage results. Its Current scores were 320, 320 and 280 out of 320 across seeds. Its Best advantage over Dense was just one landing. The original CNN also differs in activation and width, so this comparison cannot isolate the effect of adding a second dense layer.

A further six trials used 48 flights for 100 mixed generations, a larger total flight budget. Average pooling scored 639/960 Current and no pooling scored 637/960. Both failed on seed 27. The [36-run results](../../experiments/gravity-results.csv) include unsuccessful runs and actual training times. Some trials shared CPU resources. These are fixed-work comparisons.

A sequential seed 7 repeat with the packaged release took 45.33 seconds of training for the average-pool CNN and 29.61 seconds for Dense. Both Best controllers landed 320/320 on the comparison starts. Other computer activity can affect timing. Retraining reproduced the example's weights, optimizer state, normalization statistics, history and both winning controllers exactly. Only the save time and spelling of the gravity group key changed. Both automated suites and the extracted Windows ZIP checks passed.

## Independent starts and retention

After choosing the architecture, we tested the saved seed 7 model on 256 new starts per gravity. The [holdout results](../../experiments/gravity-holdout.csv) include every level from the test, the fourth training seed and the two continuation runs.

| Gravity | Original Current | Original Best | Current after 40 generations at 10.5 only | Current after 40 generations with 10.5 added |
| --- | ---: | ---: | ---: | ---: |
| 6.8 | 256 | 256 | 230 | 256 |
| 7.4 | 256 | 256 | 250 | 256 |
| 8 | 256 | 256 | 254 | 256 |
| 8.75 | 256 | 256 | 256 | 256 |
| 9.5 | 255 | 256 | 256 | 254 |
| 10.5 | 224 | 209 | 229 | 203 |
| 12 | 38 | 20 | 91 | 113 |

Keeping earlier levels in the pool protected low-gravity performance for Current in this trial. It did not improve Current at 10.5. The single-gravity branch's Best actually landed all 256 at both 6.8 and 10.5. Compare both snapshots before choosing one. This one continuation experiment cannot predict which schedule will win on another seed.

## Reproduce the experiments

From the repository root in PowerShell, build the [Windows package](05-implement-the-plan.md) first. Python is only needed for the experiment harness. The standalone app can run gravity checks without it.

```powershell
dist\Orbit\Orbit.exe gravity-check --load examples\Gravity-CNN.orbit --pool "6.8,7.4,8,8.75,9.5"
python experiments/gravity.py
python experiments/gravity.py --warm
python experiments/gravity.py --layouts full avg --games 48 --generations 100
python experiments/gravity.py --measure build/comparison.csv
python experiments/gravity.py --retention
python experiments/gravity.py --holdout build/holdout-results.csv
pwsh -File tests/release.ps1
```

The harness defaults to one training process. Use `--jobs` to run independent trials concurrently. The holdout generator uses seed 70921, uniform horizontal starting positions across the spawn range, and identical initial states across all levels. Keep the holdout separate when tuning further. The next review should compare an explicit gravity observation with the current inputs across fresh seeds and equal time budgets.
