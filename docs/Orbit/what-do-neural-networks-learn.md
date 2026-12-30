# Orbit case study 1 · What do neural networks actually learn?

**A rocket lands safely 62 times out of 64 at gravity 3 and 63 times out of 64 at gravity 12. How often will it land at 6.5?** Write down your prediction before you fly it.

This experiment separates three questions. Does the controller **retain** an old skill? Can it **relearn** that skill faster? Can it **generalize** to a gravity it has never practiced?

## Try the prediction in Orbit

1. Save any work you want to keep. Choose **Load** and open [Gravity-Switch-37.orbit](../../examples/Gravity-Switch-37.orbit) from the `examples` folder.
2. Go to **Train → Physics**. In the **Gravity test** field, enter `3, 6.5, 12` and click **Test gravity levels**. Leave the training gravity alone.
3. Read **Current**. Each level gets the same 64 starting situations. **Best** can refer to an earlier controller for the active training task. Comparing Current throughout lets you follow what the same network retains.
4. Load [Gravity-Switch-17.orbit](../../examples/Gravity-Switch-17.orbit) and repeat the check. Did your prediction work for both?

| Saved controller | Gravity 3 | Gravity 6.5 | Gravity 12 |
| --- | ---: | ---: | ---: |
| Switch 37 | 62/64 | **45/64 (70.3%)** | 63/64 |
| Switch 17 | 64/64 | **64/64 (100%)** | 64/64 |

The first controller fell below 75% between two strong results. The second handled the gap perfectly on these starts. Both had the same layout. We changed the random seed and trained until each target was met, so the amount of practice differed too. These results alone cannot tell us which difference mattered.

For a fresh sample, choose **Test → Current**, enter only `6.5` and select **Start test**. Stop after several hundred flights and record the landing rate and count. Change the test seed and repeat. This measures the controller without training it. Expect some variation between samples.

## Train your own controller

Start with a fresh session and the default settings. In **Training**, set **Random seed** to `37`, **Generations** to `25` and **Flights per generation** to `24`. Apply the settings. Open **Design**, choose **Dense** and edit the three hidden layers.

| Layer | Nodes | Activation |
| --- | ---: | --- |
| Dense 1 | 20 | ReLU |
| Dense 2 | 60 | ReLU |
| Dense 3 | 10 | ReLU |
| Actor output | 2 | Tanh |

ReLU passes positive values through and sets negative ones to zero. Tanh keeps the two commands between −1 and +1. Orbit maps them to throttle and steering.

Choose **Build new network** once. Rebuilding between gravity changes erases the learning you want to measure.

1. **Learn at 12.** Disable **Gravity pool**, set **Gravity** to `12` and click **Apply physics**. Start training. After each 25-generation block, use the fixed gravity test above. Resume in blocks until Current lands at least 62 of 64 at 12. This is our working definition of “close to 100%.” The training rate includes exploratory actions and may differ.
2. **Switch to 3.** Record all three scores before further training. Set gravity to `3`, apply physics and **Resume training** in the same session. Repeat the checks until Current meets the target at 3. What happened to its score at 12?
3. **Return to 12.** Check Current at 12 before resuming. A high score before further practice shows retention. If it dropped, count how many additional generations it takes to recover. Compare that with the first time it learned 12.
4. **Alternate again.** Repeat at 3 and then 12. Save a separate copy after each switch. Keep 6.5 out of training. If the target takes too long, record where you stopped. A failed recovery is useful evidence too.

### What happened in one run?

We checked every 25 generations and gave each gravity at least one block of practice per visit, even when it already met the target. These are the results for seed 37 at the end of each visit.

| Training gravity | Generations added | Total generations | At 3 | At 6.5 | At 12 |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 12 | 75 | 75 | 0/64 | 0/64 | 64/64 |
| 3 | 125 | 200 | 63/64 | 20/64 | 30/64 |
| 12 | 50 | 250 | 64/64 | 64/64 | 62/64 |
| 3 | 50 | 300 | 64/64 | 31/64 | 63/64 |
| 12 | 25 | 325 | 62/64 | 45/64 | 63/64 |

The first return to 12 took 50 generations to meet the target, down from 75. Before the final visit, the controller already landed 63/64 at 12. **No retraining was needed to meet the target that time.** Meanwhile, the score at 6.5 fell from 64 to 31 after more practice at 3. Checking only the two training gravities would have hidden that loss.

## Where does the learning stop?

A neural network learns a function that maps observations to actions. Orbit gives the actor 13 observations, including height, velocity, tilt and fuel. Gravity affects the rocket’s motion and the scaling of some observations. The actor receives no separate gravity reading. As it flies, each action changes what it will observe next.

Testing at 6.5 after practicing at 3 and 12 is **interpolation** in the gravity range. The controller still has to handle a sequence of flight conditions it may rarely have seen. The middle gravity can produce a worse landing rate than either endpoint.

For **extrapolation**, try conditions beyond the training range. Load [Gravity-Range-7.orbit](../../examples/Gravity-Range-7.orbit). This controller started fresh with the same layout, seed 7 and the gravity pool `3, 5, 6, 8` enabled for 200 generations. Test Current at `3, 5, 6, 6.5, 8, 9, 10, 11`.

| Gravity | 3 | 5 | 6 | 6.5 | 8 | 9 | 10 | 11 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Landings out of 64 | 64 | 64 | 64 | 64 | 64 | 61 | 36 | 7 |

This controller coped well at 9 and struggled at 10 and 11. Another controller may reach a different limit. Try training a second copy from scratch with 9 added to the pool. Keep the seed, layout and training budget fixed. Does practicing at 9 improve landings at 10 and 11? Check whether any of the original scores dropped too.

## A parallel with coding assistants

A language model may produce a convincing answer for a familiar programming task and still make mistakes with an uncommon library or a poorly represented use case. Sparse, outdated or biased examples can leave gaps. Orbit illustrates how to investigate a gap. It cannot establish what a particular language model saw during training.

Try the same habit with generated code. Predict where it might fail, test a familiar case, then try a realistic case the examples left out. **Which result changed your mind?**
