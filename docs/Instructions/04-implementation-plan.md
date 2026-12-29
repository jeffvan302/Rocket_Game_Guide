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

## Proposed build order for Stage 06

1. **Measure the original.** Record a repeatable flight, a short training run, and a saved session. Capture observations, actions, rewards, outcomes, and timing. Map the 53 reference items to checks, including Windows equivalents for Python-specific commands.
2. **Build the simulator and command-line trainer first.** Keep physics on a fixed time step independent of display speed. Reproduce the flight and test saving, loading, and resuming trusted `.pt` sessions, including both models, the optimizer, and normalization.
3. **Profile a batch of flights.** The [original loop](https://github.com/jeffvan302/ml_rocket_lander/blob/9a36f086a161f904ce572b5d0fdb6e85c180ba0b/rocket_lander/training.py#L643-L694) batches model decisions, transfers results to CPU arrays, then advances each flight individually. Time these operations separately. If physics dominates, update many rockets together using arrays. Consider a compiled C++ routine only if the measured gain justifies another language.
4. **Connect the desktop interface.** Exchange commands and generation summaries with the training process. Pause flight drawing while training, refresh graphs and the network each generation, and play the selected model when training pauses or ends. Test pause, stop, and resume separately.
5. **Add the artwork in layers.** Start with a simple silhouette to check motion, scale, and orientation. Add the artwork below and measure each layer's cost.
6. **Package and verify.** Test the Windows launcher on a clean machine without Python installed. Check desktop and command-line workflows, run the feature checks, and take the results into [Stage 07](07-code-review.md).

## Rocket art and effects

- Draw an original high-resolution rocket with a clear nose, contrasting fins, and visible landing legs. Export a transparent body sprite and rotate it around the simulated center of mass. Keep the collision shape independent of the artwork.
- Anchor a separate animated exhaust sprite at the nozzle. Use throttle for flame length and gimbal angle for direction. Pack animation frames into a [sprite sheet](https://doc.qt.io/qt-6/qml-qtquick-sprite.html).
- Add a short fading trail, a pad shadow, and a small burst of dust at touchdown. Cap particle counts and compare playback with effects on and off. Keep the pad edges and telemetry readable at the smallest supported window size.

## Proposed performance checks

The first test machine runs Windows 11 Pro with a Ryzen 9 5900X and Radeon RX 6700 XT. These targets apply to this machine. No benchmarks have run yet.

| Question | How to test it |
| --- | --- |
| Does training improve? | Compare five runs after warm-up per version with the same seeds, settings, and workload. Aim for twice the original median simulation steps per second. Also report games per second, landing rate, and mean score so quicker crashes cannot masquerade as improvement. |
| Does the GPU help training? | Compare end-to-end CPU and available GPU runs with the default 8–40–8 network and a larger one. Include data transfers. If no compatible training backend is available, record that limitation and use CPU training. |
| Does playback stay smooth? | Target 60 frames per second at 1920 × 1080. Aim for 95% of frames within 16.7 ms with effects, charts, and network visible. Check resizing and larger networks separately. |
| Does it feel lightweight? | Measure installed size, cold launch time, and idle memory against the original. During training, aim for visible button feedback within 100 ms even when a pause must wait for a generation to finish. |

**Next — [Stage 05](05-plan-review.md).** Challenge the proposed stack, the packaging cost, and the performance targets before coding. Decide which measurements would justify switching platforms.
