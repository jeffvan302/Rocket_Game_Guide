# Feature iteration template

Connect to GitHub once in [Stage 1](../README.md#stage-1--connect-to-github). Copy the block below for the initial build and again for each new feature. Keep earlier entries so you can trace a decision back to the request that led to it.

```markdown
# Iteration [number] · [feature]

Project and branch [name]
Starting revision [commit or first build]

## Stage 2 · Define requirements

Who needs this change and why?

| ID | New or changed outcome | Example that would pass |
| --- | --- | --- |
| [ID] | [what a user can do] | [starting condition, action and expected result] |

What existing behavior must keep working?
What is outside this iteration?

## Stage 3 · Implementation plan

What steps will deliver the outcome, and in what order?
How do inputs become results? What data changes and what must stay untouched?

| Step | Requirement ID | Reuse or change | How to check it |
| --- | --- | --- | --- |
| 1 | [ID] | [component and dependency] | [test or experiment] |

## Stage 4 · Critical review of the plan and assumptions

Which assumption could cause the most harm if it is wrong?
How could the proposed checks pass even if the feature fails?
What decision or experiment resolves that risk?
What changed in the plan after review?

## Stage 5 · Implement the plan

- Working revision and changes made [commit and description]
- How to run the feature [steps]
- Tests and experiments [expected and actual results]
- Deviations from the plan [what changed and why]

## Stage 6 · Code Review - Be Critical / Bug fixes

| Finding and impact | How to reproduce | Fix | Regression test and result |
| --- | --- | --- | --- |
| [issue] | [steps] | [change] | [failed before, passed after] |

- Which new and existing workflows passed?
- What did the security and performance checks show, where relevant?
- What remains unverified? Does it block completion?
- Which verified revision was pushed to GitHub?
- Which new request, if any, should start the next iteration at Stage 2?
```

[Return to the six stages](../README.md) or [see how Orbit used the cycle twice](six-stages-in-practice.md).
