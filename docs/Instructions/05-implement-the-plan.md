# Stage 5 · Implement the plan

Use the [implementation plan](03-backend-implementation.md) and checkpoints in Git history to follow the implementation. Work from the root of this repository in PowerShell. The final application is named Orbit.

## A · Establish a reference

Use Visual Studio x64 desktop C++ tools, CMake, Ninja, Qt 6.10.2 (MSVC x64) and the CPU distribution of PyTorch 2.11.0. The build script accepts `-Qt` and `-Torch` roots. The latter contains include and lib folders. Development dependencies are separate from the packaged application.

1. Build with `pwsh -File build.ps1`. At this checkpoint, run `build\Orbit.exe` with the Qt bin and Torch lib folders on PATH.
2. Multiply ten rows of thirteen ones by a 13 by 2 matrix of ones. Predict the mean squared output. LibTorch reports 169 and a mean weight gradient of 13. Python PyTorch gave the same result to float precision. If a DLL is missing, check the runtime library paths and release configuration.
3. For the reference only, run `python experiments/reference.py PATH_TO_REFERENCE` using the [pinned original](https://github.com/jeffvan302/ml_rocket_lander/tree/9a36f086a161f904ce572b5d0fdb6e85c180ba0b). This writes a shared list of evaluation starting conditions and prints seed, training seconds, steps, peak training landing rate and deterministic landings out of 64. The new application never imports the reference project.

The initial check establishes native support. Finish real UI and offline tests with the integrated build.

## B · Predict a flight step

Build again and run `build\FlightCheck.exe` in the build environment. In `src/flight.h`, the rocket starts this exercise at 50 metres, at rest. With no thrust and gravity 9.5, the first 0.1 second step gives a vertical speed of −0.95 m/s, then a height of 49.905 m. Try changing gravity and predict the new height first. The throttle signal −1 means off, while 0 means half power.

Check the four terminal outcomes and invalid configuration checks in `tests/flight.cpp`. Landing uses the rocket center at half its height. Orbit retains impact velocity for analysis.

## C · Learn from a batch

Run `build\Orbit.exe smoke-test` for a short update. In `src/trainer.h` follow a flight from 13 observations to throttle and turn, reward, then the advantage used to update the model. The actor samples controls, the critic estimates future reward. A positive advantage favors the sampled action. PPO limits how far action probabilities can move in one update.

The best controller is frozen before the update. New observation statistics apply to the next generation. Compare that snapshot with the current model after training. A run with no landings is an honest result. Run more generations before judging a model.

## D · Verify a checkpoint

Run these from the build shell, or use the packaged Orbit executable.

```powershell
build\Orbit.exe headless-train --generations 1 --games 4 --save build\first.orbit
build\Orbit.exe headless-train --load build\first.orbit --generations 1 --games 2
ctest --test-dir build --output-on-failure
```

Expect generation 1 then 2. The second invocation leaves the source file alone unless you request another save. A checkpoint includes both models, Adam moments, counters, normalization, settings and metrics. The generation index and seed reconstruct the next random stream. In `tests/trainer.h`, compare six uninterrupted generations to two runs of three. A corrupt optimizer or incompatible model must fail explicitly.

## E · Compare results on the clock

Run the same workload with seeds 11 through 15. For example, run `build\Orbit.exe headless-train --games 32 --seed 11 --generations 5000 --seconds 30 --evaluate experiments/starts.csv`. Timing ends at a generation boundary. Compare landed flights on the same evaluation starts and distinguish current from best. See the review for results and limits.

To isolate PPO update overhead, use a developer PowerShell with matching CPU Python PyTorch and LibTorch releases. Dot-source `. .\build.ps1 -Package` to set the Qt environment, then run `cmake --build build --target Compare` and `python experiments/compare.py 100`. Only this experiment uses Python. It keeps the compiled flight collector, initial weights and minibatch ordering common and swaps the optimizer callback.

## F · Control the worker

Launch `dist\Orbit\Orbit.exe`. Choose a seed and flight count. Start training and pause. The worker finishes the current generation before returning control. Stop finishes the flights in progress. A partial generation stays visible and cannot win. The worker saves the final state before the interface switches back to evaluation.

Change gravity or rewards, apply, and resume. The optimizer continues from the current controller. A new comparison group keeps scores from different tasks separate. Save before changing the architecture. In the [Part 2 network editor](05-part-2-network-design.md), edit the hidden layers and choose Build new network. The compact string on the left summarizes the active architecture.

## G · Read the instrument panels

Select History, Replay, Both, or Off. Try changing the buffer size. The window counts completed training flights. A replay is a recording and never creates a new result. Highlight currently prefers a landing and then the largest reward in the visible window. This is a provisional illustration. The actual winner is selected over the whole generation.

The left axis shows landing rate. The right axis shows peak and mean scores. The chart displays up to 300 recent generations. Select Current or Best to inspect the actor weights. Drag the network panel's left edge to resize it. After a run, watch the evaluation counters or select Review flights.

## H · Trace a flight visually

In `src/scope.cpp`, follow the transformation from world position to screen coordinates. The body, articulated exhaust, landing gear and trail are vector drawings. A cached background keeps the stars, ringed planet and terrain static. Compare a flight ending at the pad with an offscreen result. The colored paths show terminal locations while the selected foreground flight moves at simulation speed.

## I · Package and check the release

On a development machine with Git, PowerShell 7, Visual Studio C++ x64 build tools, a Windows SDK, CMake, Ninja and uv, use a fresh checkout. These are example dependency locations for the tested toolchain.

```powershell
uvx --from aqtinstall aqt install-qt windows desktop 6.10.2 win64_msvc2022_64 -O "$env:TEMP\rocket-qt" --archives qtbase qtdeclarative qtsvg qttools
uv venv --python 3.12 build-deps
uv pip install --python build-deps\Scripts\python.exe torch==2.11.0 --index-url https://download.pytorch.org/whl/cpu
$torch=(Resolve-Path build-deps\Lib\site-packages\torch).Path
. .\build.ps1 -Torch $torch -Package
ctest --test-dir build --output-on-failure
pwsh -File tests/release.ps1
```

Use an empty distribution folder and close running copies first. To run the optional Python experiments, use a Python environment with matching CPU PyTorch and NumPy. The matched optimizer comparison also uses the packaged Visual C++ and Qt libraries. Build with `-Package` first. To recreate the four reference traces, run `python experiments/trace.py PATH_TO_REFERENCE` and build again.

Check that both CTest suites pass. The package test runs without the build toolchain on PATH, saves and reopens a session, tests invalid input, and checks the desktop and worker using an offscreen display. Expected negative tests report an unsupported file and invalid gravity. Look for the final success message. The test prints the path of a new folder under `build/release tests` for each run. Inspect that folder for the current captures.

Run `dist\Orbit\Orbit.exe` for the real desktop. The entire Orbit folder is required. The installer-free package includes no pretrained model. The optional 3D hull is a lit mesh drawn over the same planar simulation. The default hull is vector art. Use the animation style you prefer.

### Checkpoint map

| Work | Git revision |
| --- | --- |
| Native tensor check | `2176c36` |
| Flight model | `9a1ea72` |
| PPO | `6b77a7f` |
| Save and resume | `337f1e1` |
| Integration and desktop | `6d49d5c` |

Use `git worktree add ../Orbit-flight 9a1ea72` to explore a checkpoint without changing your current checkout. Early checkpoints intentionally contain only the lessons implemented up to that point. Follow the [review findings](06-code-review.md) before treating the build as validated on a new machine.

[Six-stage guide](../README.md) · [Orbit example](six-stages-in-practice.md) · [Stage 6 · Code Review - Be Critical / Bug fixes](06-code-review.md)
