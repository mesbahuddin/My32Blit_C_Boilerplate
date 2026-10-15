# Playground and template guide

`game.c` provides user `init/update/render`, `syscalls.c` bounds the newlib heap, `metadata.yml` describes package display fields, and `assets.yml` builds C arrays. The SDK supplies the linker script/startup/bridge; this repository does not maintain a separate `app.ld`.

[Build/setup](../../My32Blit_C/docs/01_getting_started.md) and [API lifecycle](../../My32Blit_C/docs/05_api_reference.md) describe the supported contracts. `cmake --preset MinSizeRel` followed by `cmake --build --preset MinSizeRel` produces `build/MinSizeRel/my_game.blit` when run here. To select just packaging use `--target my_game_package`. Validate before copying to `/games` on the device.

| Tab | Controls and behavior |
|---|---|
| All | LEFT/RIGHT select tabs; joystick click or UP+MENU changes resolution; MENU toggles stats |
| 0 primitives | X changes resolution; inspect font, shape and icon rendering |
| 1 synth | UP/DOWN choose waveform; A/B/X/Y play notes; joystick changes pitch/decay |
| 2 particles | A/B/X/Y generate particles, LED flashes and rumble; tilt changes gravity |
| 3 sensors | Input/tilt telemetry; X toggles requested brightness 0.5/1.0 |
| 4 saves/files | UP/DOWN change value; B saves, A loads; X switches slot 0/1; Y appends and reads the app log |
| 5 memory/audio | A allocates 512 bytes, B frees it, X probes allocation failure, Y queues a PCM burst; measured heap/audio/frame counters |

The stable identity is `my32blit_playground`. New projects should choose their own stable ID before save/load and retain it across package renaming. Save slots have CRC envelopes/backup recovery; the demo log is the shared SD-root `playlog.txt`; arbitrary file paths are not automatically namespaced. Old global `save.dat` is not automatically imported. [P4 format and hardware evidence](../../My32Blit_C/docs/14_phase4_api_saves_outputs.md).

To turn this into a game, keep the bounded syscalls and lifecycle entry points, replace the demo state/rendering and define only needed assets. Remove unused example code rather than changing shared SDK behavior. Use length-aware sprite loading for external bytes and release decoded surfaces. Return nonzero from update to exit, or use HOME. Blocking game loops must cooperate with input/flip/watchdog APIs. Outputs and audio callbacks are cleaned when leaving an app.

Optional diagnostics: configure `BLIT_BUILD_P1_DIAGNOSTIC=ON` for memory/startup checks and `BLIT_BUILD_P4_DIAGNOSTIC=ON` for paired save/output contracts. The latter apps have independent IDs and are diagnostic packages, not dependencies of the playground. Their device acceptance does not substitute for checking the playground's own UI.

For a new game with only the lifecycle callbacks, a movable icon and build/assets/metadata setup, use the [minimal game generator](../../My32Blit_C_Tools/docs/project_generator.md) instead of pruning these playground tabs. Both approaches use the same hardened SDK helpers and callback contract.

The sixth tab uses the new [memory/audio diagnostics](../../My32Blit_C/docs/16_optional_memory_audio_diagnostics.md). Firmware 1.1 still supports saves/outputs; its unavailable runtime counters are labelled as requiring firmware 1.2. The largest free block is N/A rather than inferred from total free bytes.
