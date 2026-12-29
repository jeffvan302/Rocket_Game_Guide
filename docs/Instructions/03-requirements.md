# Stage 03 · Define requirements

**Status — Draft.** The goal is to train a neural network to land a rocket safely on a pad, watch it fly, and experiment with how it learns.

## Game requirements

- **R04** — Run the application and its command-line tools on Windows only.
- **R05** — Preserve all features of [Rocket Landing Lab at revision 9a36f08](https://github.com/jeffvan302/ml_rocket_lander/blob/9a36f086a161f904ce572b5d0fdb6e85c180ba0b/README.md).
- **R06** — Make simulation and training fast, measured in simulation steps and completed games per second.
- **R07** — Improve the graphics and keep the interface responsive during training, playback, and window resizing.

## What feature parity covers

Use the [53 reference requirements](https://github.com/jeffvan302/ml_rocket_lander/blob/9a36f086a161f904ce572b5d0fdb6e85c180ba0b/project_requirements.md) for detailed behavior, settings, defaults, and checks. The Windows target and freedom to choose a language replace the original platform and technology constraints. The numbers below refer to that specification.

| Area | Features to retain | Reference items |
| --- | --- | --- |
| Launch and automation | Windows launcher without a separate Python install, desktop mode, command-line training without graphics, load/save, generation and game counts, and seeds | 1–5 |
| Verification | Independently testable components, automated regression tests, smoke checks, and short training runs from scratch and from a saved session | 6–7, 49–50 |
| Flight | Custom 2D physics, varied starting conditions, continuous throttle and steering, fuel, wind, fixed or randomly selected gravity, and configurable landing limits | 8–10, 30–34 |
| Learning | Actor-critic reinforcement learning with Proximal Policy Optimization (PPO), multiple games trained in batches, all 13 inputs, and consistent input normalization during training and playback | 11–13, 45 |
| Training controls | Start, resume, pause after a generation, or stop after active flights finish. Rank complete generations by landing rate then mean score, and protect the best model from partial results. | 14–17, 25–26 |
| Experiments | Edit network layers and activations, PPO settings, physics, rewards, and penalties. Distinguish errors from warnings and apply compatible changes without losing training progress. | 20–21, 27–37 |
| Live interface | Adaptive scrolling controls, rocket animation with trail and telemetry, active gravity, landing and score graphs, and a resizable view of all actor nodes and weighted connections | 23–24, 38–44 |
| Playback | Pause animation while training, refresh graphs and network each generation, then continuously fly the current or best model while paused or finished. Show the last result and counts for landings, crashes, offscreen losses, and timeouts. | 22, 26, 39, 51–53 |
| Saved sessions | Load existing trained models and resume compatible sessions with both models, optimizer, settings, history, metrics, normalization, and metadata. Retain older single-model loading where possible. | 18–21, 46–48 |

## Choices for planning and review

The language and graphics toolkit are open. Python is optional. Preserve the reference trainer's ability to [detect available accelerators and fall back to the CPU](https://github.com/jeffvan302/ml_rocket_lander/blob/9a36f086a161f904ce572b5d0fdb6e85c180ba0b/rocket_lander/training.py). A CPU may be faster for the small default network. Compare training speed on the target Windows machine before choosing a default. Evaluate GPU rendering separately using frame times and control responsiveness.

Agree on hardware, speed targets, and how to load the existing `.pt` files during planning. Use the same settings and workload when comparing the two versions.

## Learning guide requirements

- **R01** — Teach beginners to program by building a rocket game.
- **R02** — Use machine learning techniques to teach programming concepts.
- **R03** — Give learners step-by-step instructions they can follow to reproduce the project.

## How to add a requirement

1. Record the request in the [instruction log](README.md).
2. Give each new outcome the next available ID. Keep the ID when you revise the wording.
3. Describe what the player or learner should be able to do in one sentence. Save technical choices for planning.

**Checkpoint** — Read through the list together and agree on what belongs in the first version. Then move on to the [implementation plan and review](../README.md#what-comes-next).
