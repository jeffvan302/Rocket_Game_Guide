# Rocket Game Guide · Numbered instructions

The numbers 001 onward identify requests in the order we received them. Several requests can belong to the same stage. We use the current stage numbers throughout this log. See the [universal six-stage guide](../README.md) or [follow two iterations of Orbit](six-stages-in-practice.md).

## 001 · Keep the project synchronized with GitHub

1. Before coding, give your assistant a standing instruction to keep the project synchronized with a version control service. Use the [sample mandate](../README.md) with your own repository URL.
2. For this guide, use [jeffvan302/Rocket_Game_Guide](https://github.com/jeffvan302/Rocket_Game_Guide.git) and keep completed changes synchronized with it.

Follow [Stage 1 · Connect to GitHub](01-connect-to-github.md). This requirement continues throughout the project.

## 002 · Make the project reproducible for learners

1. Document the project stages in `docs/`.
2. Create `docs/Instructions/` with that capitalization.
3. Itemize instructions here in the order they arrive.
4. Give readers enough detail to reproduce each stage and check their results.
5. Teach programming through machine learning techniques as the project develops.

See [Maintaining the Rocket Game Guide](maintaining-the-guide.md) for this repository’s documentation setup.

## 003 · Explain why the mandate comes first

This expands instruction 001 and belongs at the beginning of [Stage 1](01-connect-to-github.md).

1. Explain how to return to a working version when a change goes wrong.
2. Show how learners can share their code or keep it private.
3. Show how to continue development on another computer.

## 004 · Define requirements before planning or coding

1. Start with a short, itemized list of requirements.
2. Once the requirements are agreed, write the implementation plan.
3. Review outstanding decisions and assumptions behind the plan.
4. Begin coding after that review.

Start with [Stage 2 · Define requirements](02-requirements.md).

## 005 · Finish development with a code review

1. Add [Stage 6 · Code Review - Be Critical / Bug fixes](06-code-review.md) as the final stage.
2. Review the code for bugs, opportunities to improve performance, and security concerns where relevant.
3. Identify and complete any remaining tests before closing development.

## 006 · Challenge assumptions and processes at both reviews

1. In [Stage 4](04-plan-review.md), question the assumptions and methods behind the implementation plan.
2. In [Stage 6](06-code-review.md), revisit those assumptions and examine how development and testing actually worked.
3. At both stages, give the user a candid assessment of the most important risks, alternatives, and recommended actions.

## 007 · Define the Windows Rocket Lander project

1. Use [ml_rocket_lander](https://github.com/jeffvan302/ml_rocket_lander/blob/9a36f086a161f904ce572b5d0fdb6e85c180ba0b/README.md) as the feature baseline and retain all existing functionality.
2. Target Windows only and prioritize fast simulation and training.
3. Improve the interface graphics and responsiveness.
4. Leave the language open. Assess CPU and GPU performance separately for training and graphics.

See [Stage 2 · Requirements R04–R07](02-requirements.md). The idea that a small network runs faster on the CPU remains an assumption to test.

## 008 · Compare platforms and plan the graphics

1. Move to [Stage 3 · Implementation plan](03-implementation-plan.md).
2. Compare languages and graphics platforms, including Unreal Engine, for the Windows application.
3. Favor a lightweight solution with strong graphics performance.
4. Plan for original rocket sprites and effects, and measure their impact on performance.

## 009 · Expand the phased plan and identify open decisions

1. Give each [implementation phase](03-implementation-plan.md#delivery-sequence) a deliverable and an exit check.
2. Map the guide goals and all 53 original items to [acceptance checks](03-acceptance-checklist.md).
3. List the [decisions for the project owner](03-implementation-plan.md#confirmed-decisions) separately from questions that measurements can answer.

## 010 · Confirm the build and show learning in progress

This updates entries 007–009. See the [confirmed decisions](03-implementation-plan.md#confirmed-decisions) and [training display](03-implementation-plan.md#recent-flight-display).

1. Rebuild from scratch for Windows 11 x64. Include all runtime dependencies for offline use.
2. Start with fresh models and a new session format. Leave legacy imports and exports out.
3. Prioritize maximum training performance. Use CPU neural networks now. Allow a separate CPU/GPU comparison at code review.
4. Demonstrate learning during training using multiple recently completed flights. Show crashes and landings and fade older rockets as new flights arrive.
5. Compare realistic 2D, instrumented 2D, or 3D according to their measured performance. Test Python and compiled physics, graphics speed, memory, package size, and Qt Quick suitability.
6. Revisit the evidence at Stage 6 and plan another iteration for the remaining trade-offs.

## 011 · Review the phased plan critically

1. Check the plan for gaps, conflicts, and assumptions before starting development.
2. Record what is ready, which decisions need input, and what still requires experiments.
3. Link findings to [Stage 4](04-plan-review.md) and the [additional checks](03-acceptance-checklist.md#stage-4-review-checks).

## 012 · Confirm model selection and display options

1. Select the exact controller that flew the winning generation, including its normalization statistics.
2. Implement fading history and human-speed replay as selectable views, separately and together. Compare usability and appearance. Consider a best recent flight, leaving the metric for later.
3. Prioritize [learning success over time](03-implementation-plan.md#learning-progress-per-second). Use flights per second for diagnosis.
4. Test [direct C++ PyTorch training with LibTorch](03-implementation-plan.md#cpu-trainer-comparison) against Python and measure Qt Quick latency and stutter independently. Retain CPU training.

These decisions resolve entry 011's open questions and refine the performance priority in entry 010.

## 013 · Implement the complete project

1. Work through [all nine phases](05-implement-the-plan.md) in one development cycle.
2. Test outstanding technology and graphics choices as the application takes shape.
3. Build the self-contained Windows distribution, perform the [code review](06-code-review.md), and document the [results and remaining risks](06-results.md).

## 014 · Implementation Part 2 — Refine the network and scenery

1. Add a third [Design tab](05-part-2-network-design.md) next to Current and Best. Load the active layout and edit node counts and activations as a list.
2. Explain activation functions such as ReLU and explore convolution and pooling for this sensor-based controller.
3. Identify input and output nodes on hover, including their values when available.
4. Keep the responsive CPU trainer. As a secondary refinement, animate the planetary sky and let passing light affect the hull.

## 015 · Implementation Part 2 — Inspect convolution layers

1. In both Current and Best, [show the convolution layout](05-part-2-network-design.md#inspect-a-convolution) when the pointer moves over a hidden node.
2. Place the pop-up at the bottom of the network panel so the selected node remains visible.

## 016 · Stage 6 — Review the CNN and test mixed gravity

1. Review the learning code and test a small convolutional controller with two dense layers against alternatives.
2. Identify a working starting point learners can change. Check whether one controller retains performance at different gravity levels.
3. Record the [review, training recipe and evidence](06-gravity-review.md), including failures.

## 017 · Summarize how the six stages shaped Orbit

1. [Trace the six stages](six-stages-in-practice.md) from version control through requirements, planning, critical review, coding and code review.
2. Show which assumptions the plan review challenged and which bugs the working application revealed.
3. Explain how agreed outcomes and reusable tests let development proceed while technical questions remained open.

## 018 · Give learners and application users separate starting points

1. Introduce the project in the [repository README](../../README.md) as a programming guide that uses machine learning. List the instructional documents first.
2. Follow the learning links with a separate [application guide](../../README.md#use-orbit) for readers who want to run Orbit.

## 019 · Iteration 2 — Speed up demonstrations and assess a frozen controller

1. Add [second-iteration requirements](02-requirements.md#iteration-2-testing-options) alongside the original requirements.
2. Consider 100–300% replay and a continuous Test action using Current or Best. Show multiple flights, landing rate, peak score and mean score without learning.
3. Include testing across gravity levels. [Plan the changes and review the risks](iteration-2-testing.md) before writing code.

## 020 · Iteration 2 — Refine evaluation and the wide-screen layout

1. Keep viewing speed independent of physics. Test the selected model on fresh scenarios without changing its weights, training statistics or optimizer state. Count each flight only once.
2. Compare gravity levels over enough varied starts of similar difficulty. Assess [coverage per level](iteration-2-testing.md#how-to-compare-gravity-levels) without requiring identical starts in continuous Test.
3. During Test, split the chart area equally between training on the left and testing on the right.
4. Let the user drag the network panel farther left to enlarge both the network view and the editor.

These decisions refine [request 019](02-requirements.md#iteration-2-testing-options). See the [layout and acceptance checks](iteration-2-testing.md#wide-screen-layout). This request covered Stages 2–4.

## 021 · Iteration 2 — Check readiness for implementation

1. Review the plan against Orbit’s existing controls and identify any remaining gaps before coding.
2. Separate [recommended starting choices](iteration-2-testing.md#implementation-readiness) from questions that require a working build to answer.

## 022 · Iteration 2 — Implement and verify continuous testing

1. Implement the [reviewed plan](iteration-2-testing.md) for faster playback, read-only testing across gravity levels, separate curves and a wider network workspace.
2. Follow the [implementation and verification steps](iteration-2-testing.md#stage-5--implement-the-plan) to reproduce the changes and see what the measurements showed.

## 023 · Iteration 2 — Review Orbit for bugs

1. Check the implementation for incorrect behavior. Run the existing tests and investigate cases they may miss.
2. Use the [Stage 6 follow-up review](iteration-2-testing.md#follow-up-review) to reproduce the findings and decide what needs to pass before closing them.

## 024 · Iteration 2 — Fix the four review findings

1. Correct the failed session load, lost replay paths, invalid command-line options and unreliable screenshot check from instruction 023.
2. Repeat the failing examples and run the packaged Windows checks. See [how to verify the four fixes](iteration-2-testing.md#verifying-the-four-fixes).

## 025 · Make the six stages reusable

1. Connect to GitHub once. Keep the documentation setup from entry 002 as an optional note for this project.
2. For each feature, return to Stage 2 and follow Stages 2–6. Use the [iteration template](iteration-template.md) to record the change.
3. Keep the method independent of the example. Show how Orbit expanded its requirements in [the second iteration](six-stages-in-practice.md#iteration-2--add-continuous-testing).

## 026 · Clarify Stage 3 and relate the cycle to Agile/Scrum

1. Call Stage 3 [Implementation plan](03-implementation-plan.md) throughout the guide, template and examples.
2. Keep the [six stages](../README.md) and add brief comparisons to a Sprint Goal, Sprint Planning and a Sprint Review.

## How to record the next instruction

Insert the next numbered entry above this section. Group related requests from the same message as numbered items. Link each entry to the stage it affects. Several instructions can contribute to one stage.

For a correction, reference the earlier entry and update the affected walkthrough so readers can follow the current steps. Keep proposed lessons separate from received instructions.
