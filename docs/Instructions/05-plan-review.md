# Stage 05 · Critical review of the plan

**Status — Planned.** Review the Stage 04 plan against the [requirements](03-requirements.md) before writing code.

1. **Challenge assumptions.** What must be true for the plan to work? For each important assumption, record the evidence, what would prove it wrong, and the cost of being wrong.
2. **Question the process.** Walk through the plan as a beginner. Where could someone get stuck, repeat work, or get a misleading result? Identify steps that could be simplified or tested earlier.
3. **Review open decisions.** Compare realistic options against the same requirements. Recommend one, explain the trade-off, and flag any decision the user still needs to make.

For example, if we train a rocket pilot, we might assume that copying the pilot's actions accurately means the rocket can land safely. A single missed engine burn could cause a crash. Plan to measure landing success on new flights as well as action accuracy.

## What to report at both reviews

Lead with the finding that matters most to the user. For each significant finding, explain what you observed, what remains uncertain, why it matters, and what you recommend. Include the trade-off and a way to check whether the recommendation works. If the evidence supports keeping the current approach, say why.

**Checkpoint** — Update the plan with agreed changes. Record which decisions must be resolved before coding and which assumptions need evidence from [Stage 07](07-code-review.md).
