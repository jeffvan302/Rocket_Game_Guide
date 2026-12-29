# Stage 07 · Code review

**Status — Planned.** Use this checklist once the code from Stage 06 is ready for review.

- [ ] **Bugs** — Compare the code's behavior with each [requirement](03-requirements.md). Check common actions and edge cases, such as restarting the game twice in a row.
- [ ] **Performance** — Look for unnecessary work that repeats every frame. If you find a slowdown, measure the same scenario before and after the fix.
- [ ] **Security** — Identify which risks apply. For example, if the game loads a file, check how it handles invalid data.
- [ ] **Tests** — Review existing tests against the requirements and any bugs you found. Add missing checks, run the necessary tests, and record the results.

**Checkpoint** — If a required test fails or a bug blocks completion, return to Stage 06, fix the issue, and repeat the affected checks. Mark development complete once the review is finished and all required tests pass.
