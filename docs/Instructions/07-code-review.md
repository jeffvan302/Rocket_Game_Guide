# Stage 07 · Code review

**Part 2 review.** The [Gravity CNN walkthrough and review](07-gravity-review.md) compares five layouts and tests retention under changes in gravity.

**First review complete.** Read the [verification report](07-results.md) before repeating this checklist for a later release. The Windows build has passed the automated checks. Cross-machine validation and the independent learner walkthrough remain open.

- [ ] **Assumptions** — Revisit the [Stage 05 review](05-plan-review.md). Which assumptions did the results support or contradict? Which remain untested? For example, did higher scores translate into more safe landings?
- [ ] **Process** — Repeat the documented steps from a fresh checkout. Look for missing instructions, manual fixes, or tests that could pass even when the feature fails. Explain how to prevent a repeat of each significant problem.
- [ ] **Bugs** — Compare the code's behavior with each [requirement](03-requirements.md). Check common actions and edge cases, such as restarting the game twice in a row.
- [ ] **Performance** — Look for unnecessary work that repeats every frame. If you find a slowdown, measure the same scenario before and after the fix.
- [ ] **Security** — Identify which risks apply. For example, if the game loads a file, check how it handles invalid data.
- [ ] **Tests** — Review the [acceptance results](04-acceptance-checklist.md) against the requirements and any bugs you found. Add missing checks, run the necessary tests, and record the results.

## Performance experiments and next iteration

1. Revisit the [Stage 05 findings](05-plan-review.md#critical-findings) and [additional test results](04-acceptance-checklist.md#stage-05-review-checks). Review the [experiment results](04-implementation-plan.md#experiments-and-review-cycle) for physics, renderer, art direction, memory, package size, and throughput. Compare the cost of 10, 15, and 20 flights against the history-off and headless runs. Compare history, replay and both for frame stalls, readability, visual preference and training impact. Verify the featured flight never influences the saved controller or aggregate results.
2. Review the Python PyTorch and native LibTorch results with matched physics. Prioritize success at equal elapsed time, sustained progress, and time to target. Confirm on the untouched test set. Report package size and memory alongside results.
3. Keep CPU as the default. A separate review build may compare neural CPU and GPU performance if supported. Include transfer costs, interference with rendering, and dependency size. Record missing evidence if the comparison cannot run. No automatic device change follows from a benchmark.
4. Report the measured trade-offs and recommend what to retain or change. Return to Stage 04 for a focused follow-up plan, review the revised assumptions at Stage 05, and repeat the affected implementation phases and tests before another Stage 07 review.

Use the [same reporting approach as Stage 05](05-plan-review.md#what-to-report-at-both-reviews). Tell the user which findings block completion, which improvements can wait, and what risks remain even if every test passes.

**Checkpoint** — If a required test fails or a finding blocks completion, return to Stage 06, fix the issue, and repeat the affected checks. Mark development complete once the review is finished, blocking findings are resolved, and all required tests pass.
