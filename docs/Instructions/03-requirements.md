# Stage 03 · Define requirements

**Status — Planning baseline.** The goal is to train a neural network to land a rocket safely on a pad, watch it fly, and experiment with how it learns.

## Game requirements

- **R04** — Deliver a self-contained Windows 11 x64 application with desktop and command-line modes. First launch must work offline without separate runtime installs.
- **R05** — Rebuild from scratch using the features of [Rocket Landing Lab at revision 9a36f08](https://github.com/jeffvan302/ml_rocket_lander/blob/9a36f086a161f904ce572b5d0fdb6e85c180ba0b/README.md) as the baseline, subject to the changes below.
- **R06** — Maximize improvement in safe landing success per elapsed second of training. Compare success at equal time budgets and track time to sustained success.
- **R07** — Improve the graphics and keep the interface responsive during training, playback, and window resizing.
- **R08** — Train new models from scratch. Save and resume sessions created by this application only.
- **R09** — Run neural network training and inference on the CPU. Graphics may use the GPU.
- **R10** — Show actual training flights as they finish, including where rockets land or crash. Fade older flights as newer ones arrive without making training wait for the display. Offer fading history, a human-speed replay, and a combined view.

## What feature parity covers

Use the [53 reference requirements](https://github.com/jeffvan302/ml_rocket_lander/blob/9a36f086a161f904ce572b5d0fdb6e85c180ba0b/project_requirements.md) for detailed behavior, settings, defaults, and checks. The Windows target and freedom to choose a language replace the original platform and technology constraints. The numbers below refer to that specification.

| Area | Features to retain | Reference items |
| --- | --- | --- |
| Launch and automation | Windows launcher without a separate Python install, desktop mode, command-line training without graphics, load/save, generation and game counts, and seeds | 1–5 |
| Verification | Independently testable components, automated regression tests, smoke checks, and short training runs from scratch and from a saved session | 6–7, 49–50 |
| Flight | Custom 2D physics, varied starting conditions, continuous throttle and steering, fuel, wind, fixed or randomly selected gravity, and configurable landing limits | 8–10, 30–34 |
| Learning | Actor-critic reinforcement learning with Proximal Policy Optimization (PPO), multiple games trained in batches, all 13 inputs, and consistent input normalization during training and playback | 11–13, 45 |
| Training controls | Start, resume, pause after a generation, or stop after active flights finish. Save the exact controller and input normalization used by the best complete generation, ranked by landing rate then mean score. Exclude partial results. | 14–17, 25–26 |
| Experiments | Edit network layers and activations, PPO settings, physics, rewards, and penalties. Distinguish errors from warnings and apply compatible changes without losing training progress. | 20–21, 27–37 |
| Live interface | Adaptive scrolling controls, rocket animation with trail and telemetry, active gravity, landing and score graphs, and a resizable view of all actor nodes and weighted connections | 23–24, 38–44 |
| Playback | Show recent training flights while learning and refresh the graphs and network each generation. During evaluation, continuously fly the current or best model while paused or finished. Show the last result and counts for landings, crashes, offscreen losses, and timeouts. | 22, 26, 39, 51–53 |
| Saved sessions | Save and restore both models, optimizer, settings, history, metrics, normalization, and metadata in a new versioned format. | 18–21, 46–48 |

## Changes to the reference

[Instruction 010](README.md) replaces the animation pause in item 39 with a rolling training display and removes the old file import in item 48. Existing trained brains and legacy files are outside scope. The reference serves as a behavior and speed comparison only.

The [implementation plan](04-implementation-plan.md) separates confirmed decisions from experiments. Keep the CPU as the neural network device through development. A later GPU comparison at code review requires a separate decision before changing the product.

## Learning guide requirements

- **R01** — Teach beginners to program by building a rocket game.
- **R02** — Use machine learning techniques to teach programming concepts.
- **R03** — Give learners step-by-step instructions they can follow to reproduce the project.

## Iteration 2 testing options

**New request 019 · Proposed additions.** Keep all first-iteration requirements, including normal-speed viewing and the ability to resume training. Assess I2-01 independently from continuous testing (I2-02 through I2-05). This is a second pass through Stages 03–05, separate from the earlier Part 2 network editor.

- **I2-01 · Replay speed** — Let a presenter shorten a demonstration by changing playback from normal speed (100%) up to roughly 300% mid-flight, preserving the trajectory, actions, score and outcome.
- **I2-02 · Continuous Test** — Repeatedly fly the selected Current or Best controller on varied starts with no learning. Aim for several completed flights per second, independent of display speed.
- **I2-03 · Live results** — Show recent test flights and let the viewer track completed flights, landing rate, peak score and mean score over time. Keep test and training results separate.
- **I2-04 · Gravity comparison** — Support one or more test gravity levels, matched starts and results by level and overall. Preserve the training gravity settings.
- **I2-05 · Safe return** — Stop testing, inspect the final results and explicitly resume training with both models and all training progress unchanged.

See the [iteration 2 plan and critical review](iteration-2-testing.md) for the proposed controls, impact assessment and acceptance checks. Implementation awaits review.

## How to add a requirement

1. Record the request in the [instruction log](README.md).
2. Give each new outcome the next available ID. Keep the ID when you revise the wording.
3. Describe what the player or learner should be able to do in one sentence. Save technical choices for planning.

**Checkpoint** — Read through the list together and agree on what belongs in the first version. Then move on to the [implementation plan](04-implementation-plan.md).
