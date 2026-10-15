# Template verification

Run the [full strict workspace gate](../../My32Blit_C_Tools/docs/verification.md) using the pinned environment. It makes a fresh template build, verifies its RAM/ELF/package/sprites, executes production startup/heap/bridge code under ARM emulation, and tests actual incremental builds on disposable copies. P5 has 70 passing host/ARM checks; hardware checks are separately recorded in the SDK release status.

The paired [P4 diagnostics](../diagnostics/P4.md) verified saves/output cleanup/recovery on device. The updated playground save/output UI also completed its P5 walkthrough: final distinct values 1100/1200, relaunch, append preservation and slot-1 record unchanged after a slot-0 save were verified. No full-game or physical power-loss certification is implied.
