# 32Blit C SDK playground

A standalone template demonstrating graphics, synth audio, particles/tilt, input telemetry, per-app save slots, append logs and hardware outputs.

[Template guide and controls](docs/template_guide.md) explains each tab and how to adapt the project. [SDK build setup](../My32Blit_C/docs/01_getting_started.md) covers prerequisites/tool selection. [Verification](docs/verification.md) separates build evidence from device acceptance.

From this directory:

```powershell
cmake --preset MinSizeRel
cmake --build --preset MinSizeRel
```

Validate `build/MinSizeRel/my_game.blit`, then copy to the handheld's `/games` directory using USB storage mode. Default builds include packaging; `my_game_package` is the explicit package target. Metadata/icon edits repackage without touching C sources.

LEFT/RIGHT select tabs. Tab 2 action buttons drive particles/LED/rumble; tab 3 X toggles brightness; tab 4 UP/DOWN changes value, B saves, A loads, X changes slot and Y appends/reads a log. HOME exits through firmware cleanup. The stable save identity is `my32blit_playground`; choose a different ID for a new game.

Optional P1/P4 diagnostics are documented in `diagnostics/`. The [release matrix](../My32Blit_C/docs/15_phase5_release.md) records current compatibility and pending checks.

For a small game without the playground tabs, use the Tools [minimal game generator](../My32Blit_C_Tools/docs/project_generator.md). It creates its own C source, bounded heap stubs, metadata/assets and build presets while keeping this playground available as a reference.

Tab 5 adds [memory/audio diagnostics](../My32Blit_C/docs/16_optional_memory_audio_diagnostics.md): heap usage/peak, allocation failures, PCM queue events and millisecond frame timing, with explicit allocation/free/failure/PCM test controls. Runtime counters require API 1.2; existing save/output behavior remains available on 1.1 firmware.

Asset builds also write `assets/my_game_asset_budget.json` below the build
directory. It lists encoded payload costs, sprite palettes/compression and
estimated sprite load allocations. See the Tools [budget guide](../My32Blit_C_Tools/docs/asset_budget.md)
for the distinction between payload costs and whole-program flash/RAM usage.
