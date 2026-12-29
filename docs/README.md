# Rocket Game Guide

Learn programming by building a rocket game one small step at a time. As the game takes shape, we'll use it to explore how a program can learn from examples.

Start with the [numbered instructions](Instructions/README.md). Each completed stage has a checkpoint you can use to check your work before moving on.

## Stages you can follow now

| Stage | What you'll do | How you'll know it worked |
| --- | --- | --- |
| [01 · Connect to GitHub](Instructions/01-connect-to-github.md) | Get a local copy of the project and check its connection to GitHub. | Git shows the expected repository and branch. |
| [02 · Set up the learning guide](Instructions/02-set-up-the-guide.md) | Organize the instructions and learn how to record a reproducible step. | You can follow the links from this page to each instruction and its checkpoint. |

The project currently contains documentation only. There is no game or model to run yet.

## Proposed learning path

These are possible lessons. We'll add numbered instructions as we decide what to build. The programming language, game engine, and machine learning tools are still open.

| Lesson | Programming idea | Experiment |
| --- | --- | --- |
| Make the rocket move | Variables, functions, and loops | Track height and speed. Predict what happens after one step with the engine off, then check your prediction. |
| Write a simple pilot | Conditions and tests | Use an `if` statement to decide when to fire the engine. Count successful landings over several starting conditions. |
| Collect examples | Lists, records, and files | For each decision, save the height, speed, and action. Replay one flight to check that the records match the pilot's actions. |
| Train a pilot | Inputs, labels, and prediction | Give a model height and speed as inputs. Ask it to predict the action the pilot took. Keep entire flights aside for testing before training. |
| Compare the pilots | Evaluation and debugging | Check predictions on the flights you set aside. Then run both pilots from the same new starting conditions and compare landing success. |

A model can copy most decisions and still crash if it misses a critical engine burn. That's why the last lesson measures both how often the pilots agree and how often each lands safely.
