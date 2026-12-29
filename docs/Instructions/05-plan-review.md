# Stage 05 · Critical review of the plan

**Status — Planned.** Review the [Stage 04 plan](04-implementation-plan.md) against the [requirements](03-requirements.md) before writing code.

1. **Challenge assumptions.** What must be true for the plan to work? For each important assumption, record the evidence, what would prove it wrong, and the cost of being wrong.
2. **Question the process.** Walk through the plan as a beginner. Where could someone get stuck, repeat work, or get a misleading result? Identify steps that could be simplified or tested earlier.
3. **Review open decisions.** Compare realistic options against the same requirements. Recommend one, explain the trade-off, and flag any decision the user still needs to make.

For example, a pilot might earn points for staying airborne without ever landing. Plan to compare landing rates as well as scores on the same set of new flights.

## Points to challenge for Rocket Lander

- Review the [confirmed scope](04-implementation-plan.md#confirmed-decisions). CPU training is settled for this iteration. GPU rendering remains available. Verify that the offline Windows package needs no GPU compute runtime.
- **The rolling view can mislead learners.** A burst of quick crashes can fill it while longer flights are still running. Check that it shows real completion order and that the complete generation statistics remain visible. Ask whether fading obscures failure locations.
- **A separate worker still consumes CPU and memory.** Check that trace sampling, copying and drawing are bounded. Require an off, capture-only, and full-display comparison before claiming negligible overhead. If training outpaces animation, preserve the latest results and skip stale frames.
- **Fresh saves remove the migration constraint.** Compare runtime and packaging costs on their merits. Validate new file schemas, prevent partial writes, and reject unknown formats without attempting to load legacy objects.
- **Maximum speed needs a fair comparison.** Compare matched workloads and hold learning quality constant. A change that ends flights earlier by crashing is not an improvement. Include the [experiments](04-implementation-plan.md#experiments-and-review-cycle) and [acceptance checks](04-acceptance-checklist.md) in the review.

## What to report at both reviews

Lead with the finding that matters most to the user. For each significant finding, explain what you observed, what remains uncertain, why it matters, and what you recommend. Include the trade-off and a way to check whether the recommendation works. If the evidence supports keeping the current approach, say why.

**Checkpoint** — Update the plan with agreed changes. Record which decisions must be resolved before coding and which assumptions need evidence from [Stage 07](07-code-review.md).
