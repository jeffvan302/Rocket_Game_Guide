# Rocket Game Guide

Learn programming by building a rocket game one small step at a time. As the game takes shape, we'll use it to explore how a program can learn from examples.

## First, give your coding assistant a version control mandate

Before writing any code, choose a repository on GitHub or a similar service. Give your assistant this standing instruction, replacing the bracketed text with your repository address.

> Keep this project synchronized with [repository URL]. Before starting work, check for updates. After each working step, verify the result, commit the changes with a clear message, and push them. Tell me if the push fails.

That gives you a history of working versions to revisit if something breaks. You can keep the project private, invite collaborators, or make it public. Once you've pushed your changes, you can pick up where you left off on another computer.

Start with [Stage 01](Instructions/01-connect-to-github.md) to try this workflow. The [numbered instructions](Instructions/README.md) record each request as the project develops.

## Stages you can follow now

| Stage | What you'll do | How you'll know it worked |
| --- | --- | --- |
| [01 · Connect to GitHub](Instructions/01-connect-to-github.md) | Get a local copy of the project and check its connection to GitHub. | Git shows the expected repository and branch. |
| [02 · Set up the learning guide](Instructions/02-set-up-the-guide.md) | Organize the instructions and learn how to record a reproducible step. | You can follow the links from this page to each instruction and its checkpoint. |
| [03 · Define requirements](Instructions/03-requirements.md) | List what the game and guide should do. | Each item describes one outcome in a short sentence. |

**Current stage — 03 · Requirements.** We're collecting requirements for the first version. The project currently contains documentation only.

## What comes next

4. **Implementation plan** — Once the requirements are agreed, break the work into steps.
5. **[Critical review of the plan](Instructions/05-plan-review.md)** — Challenge the assumptions and proposed process. Recommend how to resolve open decisions before coding.
6. **Development** — Implement the agreed requirements and test as you go.
7. **[Code review](Instructions/07-code-review.md)** — Test earlier assumptions against the results. Examine how the code was built and tested, review bugs, performance and security, and complete outstanding tests.

At both reviews, give the user a candid assessment. Lead with the most consequential finding, explain the evidence and uncertainty, and recommend what to change or keep.

## Proposed learning path

These lesson ideas are separate from the [draft requirements](Instructions/03-requirements.md). The programming language, game engine, and machine learning tools are still open.

| Lesson | Programming idea | Experiment |
| --- | --- | --- |
| Make the rocket move | Variables, functions, and loops | Track height and speed. Predict what happens after one step with the engine off, then check your prediction. |
| Write a simple pilot | Conditions and tests | Use an `if` statement to decide when to fire the engine. Count successful landings over several starting conditions. |
| Collect examples | Lists, records, and files | For each decision, save the height, speed, and action. Replay one flight to check that the records match the pilot's actions. |
| Train a pilot | Inputs, labels, and prediction | Give a model height and speed as inputs. Ask it to predict the action the pilot took. Keep entire flights aside for testing before training. |
| Compare the pilots | Evaluation and debugging | Check predictions on the flights you set aside. Then run both pilots from the same new starting conditions and compare landing success. |

A model can copy most decisions and still crash if it misses a critical engine burn. That's why the last lesson measures both how often the pilots agree and how often each lands safely.
