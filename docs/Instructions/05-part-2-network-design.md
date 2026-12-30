# Implementation Part 2 · Design a rocket controller

This refinement continues [Stage 5](05-implement-the-plan.md). Start with a working copy of Orbit 1.2. The experiment asks whether a small network can use fewer weights and still learn to land in the same amount of training time.

## 1. Read the brain before editing it

1. Open **Current**. Hover over the blue inputs on the left and the two outputs on the right. Select **Best** after a full generation to inspect the saved winner.
2. Find input 6, fuel remaining. Compare it with the fuel gauge. The gauge shows a percentage. The input shows the number the actor received at its last decision. Once the trainer has collected data, it centers and scales each observation using past experience. A negative number can mean less fuel than usual.
3. Watch output 1, thrust. The simulator maps −1, 0 and +1 to off, half and full power, subject to fuel. Output 2 controls steering. Positive turns right. While training or reviewing recorded flights, the diagram explains the signals without showing live numbers from another flight.

![Fuel remaining and its network input](../node-inspector.png)

The 13 inputs in order are altitude, horizontal offset, pad bearing, its sine and cosine, remaining fuel, elapsed fraction, vertical and horizontal velocities, tilt, total speed, spin and distance to the pad. Follow the same order in [Flight::observe](../../src/flight.h).

## 2. Change one thing

1. Save the session. Open **Design** next to Current and Best. The editor starts with the active network. The left panel summarizes the active layout while you edit a separate draft.
2. Select **Dense** for the original 8, 40, 8 design. The first layer has 13 inputs per node and one bias. Predict its parameter count before checking the card. Eight times fourteen gives 112.
3. Hover over the activation choices to see their curves. Change one hidden layer from ReLU to Tanh. ReLU turns negative values into zero. Tanh keeps their sign and bounds the result. Try −2, 0 and 2 on each curve. Keep Tanh on the actor output for signed controls.
4. Change a node count or use the arrows to reorder layers. **×** removes a row. The parameter count includes the actor's output layer. The critic has the same hidden layout, separate weights and a single unbounded value output.
5. **Revert** drops the draft. To run it, pause training, save the active session and choose **Build new network**. This initializes both networks and clears previous training history. **Start training** runs the new design. Save under a new name to keep both sessions.
6. Toggle **Sky motion** and **3D hull**. Watch how sunlight changes across the rocket. The graphics clock is independent of the simulator, so lighting leaves the observations and rewards unchanged.

![Editing filters and Tanh in a draft network](../network-design.png)

## 3. Try a one-dimensional convolution

Choose **Try CNN**. Read each card as a transformation of the preceding row.

| Layer | What happens | Output | Learned parameters |
| --- | --- | --- | --- |
| Conv 1D | Four filters each reuse three weights and one bias at every valid position. | 4 × 11 | 16 |
| Max pool | Take the larger value of each consecutive pair per channel. The last unpaired value drops out. | 4 × 5 | 0 |
| Dense | Flatten the 20 numbers and feed each node through Tanh. | 16 | 336 |
| Actor output | Turn those 16 values into thrust and steering. | 2 | 34 |

The preset has **386 actor parameters**. The dense baseline has **818**. Replace Max with Avg to average neighboring values. Dashed links in the diagram show pooling groups. Convolution and pooling go before dense layers. Convolution uses stride one with no padding. Pooling moves by one full window. The editor accepts up to eight hidden layers and 512 values per layer.

The rocket supplies one ordered list of sensors at each decision. A filter can mix neighboring measurements such as fuel and time even when that pairing has little physical meaning. This experiment uses neither camera images nor a history of observations. Look for evidence before adopting convolution as a default.

### Inspect a convolution

1. Build **Try CNN**, select **Current**, and hover over a node in the column of 44. The grid at the bottom unfolds this column into four filter rows and eleven positions. The orange cell is the selected node. The teal row shows where the same filter is reused. For more than six rows, the grid follows the selected row and shows nearby rows with their original numbers.
2. Find filter 2, position 6. The orange lines connect it to sensors 6–8, which measure fuel, elapsed steps and vertical velocity. Move down one node. The same kernel now reads sensors 7–9. The colors indicate layout and selection, not the strength of a response.
3. Move to a pooling node. The card shows which positions in one channel it combines and the original sensors that can affect the result. A second convolution reads across all preceding channels. Its sensor range includes every earlier window that feeds it.
4. After training a generation, repeat in **Best**. Current and Best share the layout. Learned weights can differ. Move off the nodes to bring back history and replay controls.

![Filter 2 at position 6 in a five-filter variant with Tanh](../convolution-inspector.png)

## 4. Compare landing success on the clock

From the repository root with the packaged application, use PowerShell and Python for the optional test data generator.

```powershell
python experiments/holdout.py
foreach ($layout in '8:relu,40:relu,8:relu','conv:4:3:relu,max:2,16:tanh') {
    dist\Orbit\Orbit.exe headless-train --architecture $layout --seed 7 --games 24 --generations 300 --seconds 30 --evaluate build/holdout.csv
}
```

Each run starts fresh and finishes the generation in progress when time expires. The evaluation uses the same 256 held-out starts for each controller.

| One CPU trial | Time | Generations | Current landings | Best landings |
| --- | ---: | ---: | ---: | ---: |
| Dense | 30.045 s | 186 | 256/256 | 256/256 |
| Conv 1D and max pooling | 30.113 s | 99 | 249/256 | 256/256 |

The smaller model completed fewer updates in this trial. Both winners reached the ceiling on this test. One seed cannot establish a general winner. The two presets also differ in hidden activations and width. Keep Dense as the default. To isolate pooling, change only `max:2` to `avg:2`, repeat with several seeds and compare held-out success at equal training times.

## 5. Reproduce and review the implementation

1. Trace the shape checks in [settings.h](../../src/settings.h). Keep the dense syntax for existing sessions and parse convolution, pool sizes and channel counts before allocating weights. Change a kernel on a trained session and verify that incompatible state is rejected.
2. Compare the scalar flight path with batched LibTorch operations in [model.cpp](../../src/model.cpp). The two paths must agree on channel order, activation and which trailing samples are skipped. Verify that filter weights learn and that a resumed session matches an uninterrupted one.
3. Follow [Designer.qml](../../ui/Designer.qml) for draft editing and [scope.cpp](../../src/scope.cpp) for node hit testing, shared connections and lighting. Connect the draft only when building a fresh session.
4. Rebuild with `pwsh -File build.ps1 -Package`. Run `pwsh -File tests/release.ps1`. The [editor test](../../tests/designer.h) exercises hover, the CNN preset, invalid filters, keyboard editing and building. Review the screenshots under `build/release tests`. Check the [earlier review](06-results.md) for remaining hardware and long-run tests.

**Part 2 verification.** Both CTest suites and the packaged runtime checks passed, including an extraction in a separate directory. After recompression, all 1,417 archive files matched that tested extraction byte for byte. A dense session from Orbit 1.0 trained for two generations of eight games and continued for two more in each version. The saved results matched apart from the timestamp. In one Windows run of `Orbit.exe gui --profile 2 --traces 15 --mesh` with sky motion, the 95th percentile frame interval was 16.4 ms and the 99th was 33.8 ms. This is a single machine observation with occasional longer frames.
