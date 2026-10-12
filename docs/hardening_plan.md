# Boilerplate hardening plan

The coordinated plan is [32Blit C hardening and improvement plan](../../My32Blit_C/docs/06_hardening_plan.md).

Implementation branch: `codex/32blit-hardening`. Pre-fix baseline: `74bf792`.

Boilerplate work is concentrated in P1 (bounded heap and deterministic custom-section startup), P2 (correct generated sprite rendering), P4 (real hardware outputs, independent save slots, and append behavior), and P5 (reliable incremental builds and corrected usage documentation).

Recommended follow-on features are a separate minimal game template, a memory/audio diagnostics tab, and demonstrations of recovery from missing assets or invalid saves. Keep the playground useful as a feature reference while offering a smaller starting point for games.

No hardening implementation has started. The plan was written after committing the existing state; generated indexes and caches remain local.
