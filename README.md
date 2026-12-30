# Orbit · Rocket Learning Lab

Orbit is a Windows 11 x64 desktop experiment in training a rocket to land. Each flight starts with a fresh challenge. A small neural network controls throttle and steering. Training uses the CPU. The interface draws recent flights, a human-speed replay, learning curves and the actor network.

## Run the packaged application

Extract the entire folder and double-click **Orbit.exe**. Keep the DLLs and subfolders beside it. No Python installation, download or login is required.

1. Watch a few flights of the untrained controller. The initial failures are expected.
2. Click **Start training**. Try **Both** to watch the latest 15 paths and one recorded flight in the foreground. Turquoise marks landings and orange marks losses. Flight numbers identify recordings, which can finish after the live window advances.
3. Compare the landing rate with the peak and mean scores. A partial generation cannot become the best model. Highlight selects a landing first, then the highest score in the recent window. It never controls training.
4. **Pause** finishes the current generation. **Stop** completes the active flights. When training ends, use **Current** and **Best** to compare their controllers. Click **Review flights** to revisit the last group.
5. **Pause + save** waits for the active generation to finish. **Save session** writes an Orbit file including training history and optimizer state. Save before choosing New, loading another session, or closing. The live replay buffer is temporary. Only new-format Orbit files are supported.
6. Under Physics try a gravity pool such as `6.8, 8, 9.5`. Apply it and resume training. Different task settings have separate winning controllers. To change network widths, save first, edit the layer list and choose New.

## Command line

From the extracted folder in PowerShell, run the following commands. Choose a writable folder for session files.

```powershell
.\Orbit.exe smoke-test
.\Orbit.exe headless-train --games 4 --generations 1 --save first.orbit
.\Orbit.exe headless-train --load first.orbit --games 2 --generations 1 --save next.orbit
.\Orbit.exe gui --load next.orbit
```

A generation count means additional generations. Use `--config` with a JSON object to override settings. The fields and limits are defined in src/settings.h. Unsupported shapes need a fresh session. Use `--help` for the short list of controls.

## Source and lessons

The [source repository](https://github.com/jeffvan302/Rocket_Game_Guide) contains the [learning guide](docs/README.md), [build and reproduction steps](docs/Instructions/06-development.md) and [review](docs/Instructions/07-code-review.md). Start with the small flight tests before working through the desktop implementation.

Orbit uses C++20, Qt Quick, and the CPU distribution of LibTorch. The independent Python experiments are optional developer tools. See the notices folder for runtime information.
