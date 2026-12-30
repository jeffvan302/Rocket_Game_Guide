# Stage 06 · Build Orbit

Use the checkpoints in Git history to follow the implementation. Work from the root of this repository in PowerShell. The final application is named Orbit.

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
