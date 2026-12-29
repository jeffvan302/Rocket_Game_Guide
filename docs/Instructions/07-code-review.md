# Stage 07 · Code review

**Status — Planned.** Use this checklist once the code from Stage 06 is ready for review.

- [ ] **Assumptions** — Revisit the [Stage 05 review](05-plan-review.md). Which assumptions did the results support or contradict? Which remain untested? For example, did higher scores translate into more safe landings?
- [ ] **Process** — Repeat the documented steps from a fresh checkout. Look for missing instructions, manual fixes, or tests that could pass even when the feature fails. Explain how to prevent a repeat of each significant problem.
- [ ] **Bugs** — Compare the code's behavior with each [requirement](03-requirements.md). Check common actions and edge cases, such as restarting the game twice in a row.
- [ ] **Performance** — Look for unnecessary work that repeats every frame. If you find a slowdown, measure the same scenario before and after the fix.
- [ ] **Security** — Identify which risks apply. For example, if the game loads a file, check how it handles invalid data.
- [ ] **Tests** — Review the [acceptance results](04-acceptance-checklist.md) against the requirements and any bugs you found. Add missing checks, run the necessary tests, and record the results.

Use the [same reporting approach as Stage 05](05-plan-review.md#what-to-report-at-both-reviews). Tell the user which findings block completion, which improvements can wait, and what risks remain even if every test passes.

**Checkpoint** — If a required test fails or a finding blocks completion, return to Stage 06, fix the issue, and repeat the affected checks. Mark development complete once the review is finished, blocking findings are resolved, and all required tests pass.
