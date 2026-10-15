# Boilerplate hardening plan

The coordinated plan is [32Blit C hardening and improvement plan](../../My32Blit_C/docs/06_hardening_plan.md).

Implementation branch: `codex/32blit-hardening`. Pre-fix baseline: `74bf792`.

Boilerplate work is concentrated in P1 (bounded heap and deterministic custom-section startup), P2 (correct generated sprite rendering), P4 (real hardware outputs, independent save slots, and append behavior), and P5 (reliable incremental builds and corrected usage documentation).

Recommended follow-on features are a separate minimal game template, a memory/audio diagnostics tab, and demonstrations of recovery from missing assets or invalid saves. Keep the playground useful as a feature reference while offering a smaller starting point for games.

P0 through P5 core acceptance is complete. P5 build implementation, corrected documentation, presets and all 70 strict host/ARM checks pass; all 33 examples plus Doom/Prince build/package successfully. P5 device acceptance passed: playground save/output/relaunch, corrected Doom/Prince smoke and final SD CRC/integrity checks. Broader game/example coverage remains outside this core gate. See the [current release matrix](../../My32Blit_C/docs/15_phase5_release.md), [verification](verification.md), and coordinated plan for exact evidence/limits. The CI service has not been dispatched. Generated code indexes were deleted at the user's request and remain ignored.
