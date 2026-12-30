# Rocket Game Guide

Learn programming by building a Windows rocket landing simulator and training a neural network to fly it. The rocket learns through trial and error, earning rewards and penalties for its actions.

## First, give your coding assistant a version control mandate

Before writing any code, choose a repository on GitHub or a similar service. Give your assistant this standing instruction, replacing the bracketed text with your repository address.

> Keep this project synchronized with [repository URL]. Before starting work, check for updates. After each working step, verify the result, commit the changes with a clear message, and push them. Tell me if the push fails.

That gives you a history of working versions to revisit if something breaks. You can keep the project private, invite collaborators, or make it public. Once you've pushed your changes, you can pick up where you left off on another computer.

Start with [Stage 01](Instructions/01-connect-to-github.md) to try this workflow. The [numbered instructions](Instructions/README.md) record each request as the project develops.

## Stages you can follow now

Read [How seven stages shaped Orbit](Instructions/seven-stages-in-practice.md) to follow the Best controller from a requirement to a working feature, then check that a bug found during review stays fixed.

| Stage | What you'll do | How you'll know it worked |
| --- | --- | --- |
| [01 · Connect to GitHub](Instructions/01-connect-to-github.md) | Get a local copy of the project and check its connection to GitHub. | Git shows the expected repository and branch. |
| [02 · Set up the learning guide](Instructions/02-set-up-the-guide.md) | Organize the instructions and learn how to record a reproducible step. | You can follow the links from this page to each instruction and its checkpoint. |
| [03 · Define requirements](Instructions/03-requirements.md) | List what the game and guide should do. | Each item describes one outcome in a short sentence. |
| [04 · Plan the implementation](Instructions/04-implementation-plan.md) | Compare platforms and plan the simulator, training, and graphics. | Each major choice has a reason and a way to test it. |
| [05 · Critical review](Instructions/05-plan-review.md) | Check the assumptions behind the plan. | Each significant finding has a decision or test. |
| [06 · Build and run Orbit](Instructions/06-development.md) | Train, inspect, save and resume a controller. | Complete a new run and add another generation from disk. |
| [07 · Code review](Instructions/07-code-review.md) | Review the results, limitations, and experiments. | Compare the measured evidence against the goals. |

**Iteration 2.** Review the [new requirements](Instructions/03-requirements.md#iteration-2-testing-options) and the [implementation and checks for faster replay and continuous model testing](Instructions/iteration-2-testing.md).

**Stage 07 follow-up.** [Try the trained Gravity CNN and test different gravity levels](Instructions/07-gravity-review.md).

**Implementation Part 2.** Explore the [network designer, activation functions and convolution experiment](Instructions/06-part-2-network-design.md).

**First Windows build tested.** Start with the [quick start](../README.md). The [verification report](Instructions/07-results.md) records what passed and what remains unverified.

![Training view with recent trajectories and a foreground replay](orbit.png)

At both reviews, give the user a candid assessment. Lead with the most consequential finding, explain the evidence and uncertainty, and recommend what to change or keep.

## Learning path

The [Rocket Lander requirements](Instructions/03-requirements.md) led to a C++ and Qt Quick application with a CPU LibTorch trainer.

| Lesson | Programming idea | Experiment |
| --- | --- | --- |
| Make the rocket move | Variables, functions, and loops | Track height and speed. Predict what happens after one step with the engine off, then check your prediction. |
| Judge a landing | Conditions and tests | Change touchdown speed or angle and check when a landing becomes a crash. |
| Reward a flight | Functions and data | Change one reward and observe how it affects the score for the same flight. |
| Train a pilot | Reinforcement learning | Train over batches of flights and watch the network learn to control throttle and steering. |
| Read flight history | Rolling windows and visualization | Watch the last 15 flights fade as new ones arrive. Compare what you see with the landing rate for the whole generation. |
| Compare pilots | Evaluation and debugging | Run the current and best models from the same starting conditions. Does a higher score always mean more safe landings? |
