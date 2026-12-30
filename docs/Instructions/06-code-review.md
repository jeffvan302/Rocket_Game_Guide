# Stage 6 · Code Review - Be Critical / Bug fixes

**Part 2 review.** The [Gravity CNN walkthrough and review](06-gravity-review.md) compares five layouts and tests retention under changes in gravity.

**First review complete.** Read the [verification report](06-results.md) before repeating this checklist for a later release. The Windows build has passed the automated checks. Cross-machine validation and the independent learner walkthrough remain open.

- [ ] **Assumptions** — Revisit the [Stage 4 review](04-plan-review.md). Which assumptions did the results support or contradict? Which remain untested? For example, did higher scores translate into more safe landings?
- [ ] **Process** — Repeat the documented steps from a fresh checkout. Look for missing instructions, manual fixes, or tests that could pass even when the feature fails. Explain how to prevent a repeat of each significant problem.
- [ ] **Bugs** — Compare the code's behavior with each [requirement](02-requirements.md). Check common actions and edge cases, such as restarting the game twice in a row.
- [ ] **Performance** — Look for unnecessary work that repeats every frame. If you find a slowdown, measure the same scenario before and after the fix.
- [ ] **Security** — Identify which risks apply. For example, if the game loads a file, check how it handles invalid data.
- [ ] **Tests** — Review the [acceptance results](03-acceptance-checklist.md) against the requirements and any bugs you found. Add missing checks, run the necessary tests, and record the results.

## Performance experiments and next iteration

1. Revisit the [Stage 4 findings](04-plan-review.md#critical-findings) and [additional test results](03-acceptance-checklist.md#stage-4-review-checks). Review the [experiment results](03-backend-implementation.md#experiments-and-review-cycle) for physics, renderer, art direction, memory, package size, and throughput. Compare the cost of 10, 15, and 20 flights against the history-off and headless runs. Compare history, replay and both for frame stalls, readability, visual preference and training impact. Verify the featured flight never influences the saved controller or aggregate results.
2. Review the Python PyTorch and native LibTorch results with matched physics. Prioritize success at equal elapsed time, sustained progress, and time to target. Confirm on the untouched test set. Report package size and memory alongside results.
3. Keep CPU as the default. A separate review build may compare neural CPU and GPU performance if supported. Include transfer costs, interference with rendering, and dependency size. Record missing evidence if the comparison cannot run. No automatic device change follows from a benchmark.
4. Report the measured trade-offs and recommend what to retain or change. For a new feature, return to [Stage 2](02-requirements.md) to update the scope. Plan the change in Stage 3, challenge the assumptions in Stage 4, implement it in Stage 5 and review it in Stage 6.

Use the [same reporting approach as Stage 4](04-plan-review.md#what-to-report-at-both-reviews). Tell the user which findings block completion, which improvements can wait, and what risks remain even if every test passes.

**Checkpoint** — If a required test fails or a finding blocks completion, reproduce the issue, fix it and repeat the affected checks within Stage 6. Revisit Stage 5 if the fix needs substantial rework. Mark development complete once the review is finished, blocking findings are resolved, and all required tests pass.

[Six-stage guide](../README.md) · [Orbit example](six-stages-in-practice.md) · [Start the next feature at Stage 2](02-requirements.md)
