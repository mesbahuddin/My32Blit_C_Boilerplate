# Boilerplate hardening plan

The coordinated plan is [32Blit C hardening and improvement plan](../../My32Blit_C/docs/06_hardening_plan.md).

Implementation branch: `codex/32blit-hardening`. Pre-fix baseline: `74bf792`.

Boilerplate work is concentrated in P1 (bounded heap and deterministic custom-section startup), P2 (correct generated sprite rendering), P4 (real hardware outputs, independent save slots, and append behavior), and P5 (reliable incremental builds and corrected usage documentation).

Recommended follow-on features are a separate minimal game template, a memory/audio diagnostics tab, and demonstrations of recovery from missing assets or invalid saves. Keep the playground useful as a feature reference while offering a smaller starting point for games.

Phase 0 is complete, including committed clean-source export validation. P1 host validation is complete; P2–P5 fixes have not started. See [verification](verification.md) and [Phase 0 results](../../My32Blit_C/docs/08_phase0_results.md). Generated indexes and caches were deleted at the user's request and are now ignored.

P1 now bounds the template heap through the shared SDK helper. The SDK startup applies its HOT_DATA initializers and the verifier executes both heap implementations and custom-section startup in ARM CPU tests. Build/host checks pass; device acceptance remains pending. See [P1 memory results](../../My32Blit_C/docs/09_phase1_memory.md).
