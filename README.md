# Rocket Game Guide

Use this six-stage guide to develop software with a coding assistant. **Connect to GitHub once. Start each new feature at Stage 2 and repeat Stages 2–6.** The worked example is Orbit, a simulator that uses machine learning to teach a rocket to land.

## Learn to build and extend a project

- **[Follow the six stages](docs/README.md).** Define requirements, write an implementation plan, challenge assumptions, build the feature and fix bugs.
- **[Copy the iteration template](docs/Instructions/iteration-template.md).** Record what should change, what should keep working and how to check both.
- **[See two iterations of Orbit](docs/Instructions/six-stages-in-practice.md).** Follow the initial build and the later addition of continuous testing.
- **[Read the numbered project instructions](docs/Instructions/README.md).** Trace the requests, decisions and experiments behind the example.

## Use Orbit

To explore the application without writing code, [run the Windows app](#run-the-packaged-application), [try the trained Gravity CNN](#try-the-trained-gravity-cnn) or [use the command line](#command-line).

### Orbit · Rocket Learning Lab

Orbit is a Windows 11 x64 desktop application. A small neural network learns to control the rocket’s throttle and steering by trial and error. Training runs on the CPU. Watch recent flights, replay a landing at up to triple speed and compare the current controller with the best one saved during training.

### Run the packaged application

Extract the entire folder and double-click **Orbit.exe**. Keep the DLLs and subfolders beside it. No Python installation, download or login is required.

1. Watch a few flights of the untrained controller. The initial failures are expected.
2. Click **Start training**. Try **Both** to watch the latest 15 paths and one recorded flight in the foreground. Turquoise marks landings and orange marks losses. Flight numbers identify recordings, which can finish after the live window advances.
3. Compare the landing rate with the peak and mean scores. A partial generation cannot become the best model. Highlight selects a landing first, then the highest score in the recent window. It never controls training.
4. **Pause** finishes the current generation. **Stop** completes the active flights. When training ends, use **Current** and **Best** to compare their controllers. Click **Review flights** to revisit the last group.
5. **Pause + save** waits for the active generation to finish. **Save session** writes an Orbit file including training history and optimizer state. Save before choosing New, loading another session, or closing. The live replay buffer is temporary. Only new-format Orbit files are supported.
6. Under Physics try a gravity pool such as `6.8, 8, 9.5`. Apply it and resume training. Different task settings have separate winning controllers. Use **Sky motion** to toggle the moving sun and meteors. Try the 3D hull to see the light change.
7. Hover over any node in **Current** or **Best**. The bottom panel shows its role. For convolution and pooling it maps the node to its channel and position, highlights its incoming connections and traces the window back to the original sensors. During evaluation, the tooltip also shows the last normalized input or actor command.
8. Open **Design** to edit the hidden layers and actor output. Hover over an activation to explore its curve. **Try CNN** loads an experimental convolution and pooling preset into the editor. **Revert** restores the active layout.
9. Save your current session, then choose **Build new network** and start training again. Building resets both networks, training history and optimizer state. Save session records the active model only. The draft stays in the editor until you build or discard it.

### Test a controller without training

1. Pause training or load a session. Choose **Test** above the training controls. Select **Current** or **Best**. Best becomes available after a full generation for the current task. Apply pending settings in Train first.
2. Enter one to twelve distinct gravities, for example `6.8, 8, 9.5`. Keep seed `99` to repeat a sequence of starts or change it to try new ones. **Start test** runs the selected controller continuously. The test list also appears under Physics and leaves the training pool alone.
3. Watch the total and the per-gravity results. The training curve stays fixed on the left. The test curve on the right adds a cumulative point after every eight flights per gravity. With three levels, that’s one point every 24 flights. The charts stack on narrow screens. Drag the handle on the network’s left edge to widen the diagram or editor.
4. Use **−** and **+** under the flight view for 100–300% playback. They also work when watching the live controller. Speed changes leave physics, training and test results alone. **Off** skips recording new paths during testing. Train and Test remember their own display mode, history size and replay selection. Changing the test view preserves your training recordings.
5. Choose **Stop test** to review the results. Every completed flight counts once, including any partial batch. Replays never add results. The report retains the original controller, seed and gravities even if you select a different controller. Return to **Train** to resume learning manually.

Test results stay in memory until another run, a settings or session change, or exit. Saving a session preserves training only. To compare both controllers on exactly the same starts, use **Train → Physics → Test gravity levels**.

### Orbit case studies

**[Case study 1 · What do neural networks actually learn?](docs/Orbit/what-do-neural-networks-learn.md)** If a rocket lands at gravity 3 and 12, will it land at 6.5? Predict the result, load the three sample sessions in `examples`, then try training your own controller. Compare what it remembers with how well it handles unfamiliar conditions.

### Try the trained Gravity CNN

1. Under **Training**, click **Load trained Gravity CNN**. Save any previous work first. Orbit opens the embedded example and runs 64 matching flights at each test gravity. Check the **Current** and **Best** scores in **Physics**.
2. Change the **Gravity test** list and press **Test gravity levels**. This only tests the active model. It leaves training settings and weights alone. The top landing rate includes exploration during training. The test uses deterministic commands.
3. To practice more levels, add them to the **Gravity pool**, keep earlier levels in the list and apply physics. Set the additional generations in Training, resume, and repeat the test. The pool randomly picks one gravity per flight. Resume updates Current. Best is a saved comparison for the active task.
4. **Design → Gravity CNN** copies the layout only. To reproduce the example, start fresh with seed 7, 24 flights per generation and otherwise default settings. Train 80 generations at 9.5. Enable the pool with `6.8,8,9.5` and resume for 70 more. Changing the seed can lead to very different results.

See the [Stage 6 gravity review](docs/Instructions/06-gravity-review.md) for experiments and limits.

### Command line

From the extracted folder in PowerShell, run the following commands. Choose a writable folder for session files.

```powershell
.\Orbit.exe smoke-test
.\Orbit.exe headless-train --games 4 --generations 1 --save first.orbit
.\Orbit.exe headless-train --load first.orbit --games 2 --generations 1 --save next.orbit
.\Orbit.exe gui --load next.orbit
.\Orbit.exe gravity-check --load next.orbit --pool "6.8,8,9.5"
```

When you specify `--load`, Orbit exits with an error if it cannot read the session. For training, use `--multi true` or `--multi false`. Both `--seconds` and `--interval` take nonnegative integers. Zero disables the corresponding limit or periodic evaluation. A positive interval requires `--evaluate`.

A generation count means additional generations. Use `--config` with a JSON object to override settings. The fields and limits are defined in src/settings.h. Unsupported shapes need a fresh session. Use `--help` for the short list of controls.

### Source and dependencies

Orbit uses C++20, Qt Quick and the CPU distribution of LibTorch. Follow the [build instructions](docs/Instructions/05-implement-the-plan.md) to compile it from the [source repository](https://github.com/jeffvan302/Rocket_Game_Guide). The Python experiments are optional. See the notices folder for runtime information.

For a closer look at the implementation, explore the [network design lesson](docs/Instructions/05-part-2-network-design.md) and [code review](docs/Instructions/06-code-review.md).
