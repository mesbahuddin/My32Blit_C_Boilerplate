# Template verification

Run the [full strict workspace gate](../../My32Blit_C_Tools/docs/verification.md) using the pinned environment. It makes a fresh template build, verifies its RAM/ELF/package/sprites, executes production startup/heap/bridge code under ARM emulation, and tests actual incremental builds on disposable copies. P5 has 70 passing host/ARM checks; hardware checks are separately recorded in the SDK release status.

The paired [P4 diagnostics](../diagnostics/P4.md) verified saves/output cleanup/recovery on device. The updated playground save/output UI is a separate P5 walkthrough. No full-game or physical power-loss certification is implied.
