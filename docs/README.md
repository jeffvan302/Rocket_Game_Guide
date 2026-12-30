# A six-stage guide to building and extending software

**New project?** Start at Stage 1. **Adding a feature to an existing project?** Start at Stage 2. An *iteration* is one pass from a request to a working, reviewed change. Connect the repository once and keep using it throughout every iteration.

| Stage | What you leave with |
| --- | --- |
| [1. Connect to GitHub](#stage-1--connect-to-github) | A shared history of working revisions. Set this up once. |
| [2. Define requirements](#stage-2--define-requirements) | A short list of outcomes and what must keep working. |
| [3. Backend implementation](#stage-3--backend-implementation) | A plan for the logic, data and tests behind each outcome. |
| [4. Critical review of the plan and assumptions](#stage-4--critical-review-of-the-plan-and-assumptions) | A revised plan and a way to test remaining assumptions. |
| [5. Implement the plan](#stage-5--implement-the-plan) | Working software and repeatable checks. |
| [6. Code Review - Be Critical / Bug fixes](#stage-6--code-review---be-critical--bug-fixes) | Verified fixes, test results and a record of remaining limitations. |

**First build**  1 → 2 → 3 → 4 → 5 → 6

**Each new feature**  2 → 3 → 4 → 5 → 6

[Copy the iteration template](Instructions/iteration-template.md) to use these steps on your project. You can work alone, with a team or with a coding assistant. The prompts below are starting points for each conversation.

## Stage 1 · Connect to GitHub

Create or choose a repository and decide who can see it. Clone it to your computer or connect your existing project to it. Check that your local project points to the intended repository and branch with `git remote -v` and `git status --short --branch`. If you use a coding assistant, give it a standing instruction.

> Keep this project synchronized with [repository URL]. Before starting work, check for updates. After each working step, verify the result, commit the changes with a clear message, and push them. Tell me if the push fails.

Git lets you return to a working version. Pushing lets you share changes or continue on another computer, including with a private repository. [Practice these steps with Git](Instructions/01-connect-to-github.md).

**Ready to move on when** you can find the same saved revision locally and on GitHub. Keep verifying and pushing changes in later stages.

## Stage 2 · Define requirements

Describe who needs the change and what they should be able to do. Write one short, observable outcome per item. For an existing project, keep the requirements that still apply, mark what changed and name anything that must keep working.

> List the outcomes for this request. Give each one a simple pass or fail example. Flag unclear requirements and leave implementation choices open.

**Ready to move on when** someone else can tell whether the feature works. For example, “After reopening a saved draft, the author sees the same text” gives a clearer check than “Improve saving.”

## Stage 3 · Backend implementation

Plan how the software will produce those outcomes. The backend is the logic and data behind the feature. It can run inside a desktop application, in a script or on a server. Trace an input through the rules that process it to the result the user receives. Identify what to reuse, what must change and what to test first.

> Propose an implementation plan in small steps. For each step, name the affected components, dependencies and a check that would prove it works. Separate decisions from assumptions and propose a small experiment for each important unknown.

**Ready to move on when** each requirement has a place in the plan and a way to test it. Keep the plan open for critical review before writing the feature.

## Stage 4 · Critical review of the plan and assumptions

Look for ways the plan could fail even if every planned task were completed. Check edge cases, existing behavior, data loss, performance and relevant security concerns. Question whether each proposed test measures the outcome that matters.

> Be critical. Which assumption is most likely to invalidate this plan? Show me a concrete failure, its impact and the smallest check that could expose it. Identify decisions I need to make and recommend how to resolve them.

**Ready to move on when** blocking decisions are resolved and remaining uncertainties have tests. Revise Stage 3 if the approach changes. Return to Stage 2 if the review reveals a different user need.

## Stage 5 · Implement the plan

Build one testable change at a time. Run the agreed checks as you go and record the results of experiments. Keep working revisions in Git. If a result contradicts an assumption, revisit the decision before building more work on it.

> Implement the reviewed plan. Show which requirement each change satisfies, the tests you ran and any differences from the agreed approach.

**Ready to move on when** the feature runs and another person can reproduce the checks from the recorded steps.

## Stage 6 · Code Review - Be Critical / Bug fixes

Review the actual code and exercise the feature alongside existing workflows. Try invalid inputs and interrupted operations. Recheck security and performance where relevant. Inspect the tests too. Could they pass while the feature fails?

> Review the changes against the requirements. Rank problems by impact, reproduce each bug, fix its cause and add a test that would have caught it. Run the affected checks again and state what remains unverified.

**Finish when** the agreed checks pass, blocking defects are fixed, and any remaining limitations are documented. Verify that the working revision is on GitHub. When someone requests another feature, **return to [Stage 2](#stage-2--define-requirements)** and repeat Stages 2–6.

## Worked example · Rocket Game Guide

[Follow two iterations of Orbit](Instructions/six-stages-in-practice.md). The first built a rocket simulator and trained a neural network to land it. The second expanded the requirements to let users test an existing controller without changing its training. The [project log](Instructions/README.md) records the individual requests. To run the example, see the [application guide](../README.md#use-orbit).
