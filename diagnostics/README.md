# P1 hardware diagnostic

Configure the boilerplate with `-DBLIT_BUILD_P1_DIAGNOSTIC=ON` and build target
`p1_memory`. Copy `p1_memory.blit` into `/games` on the device SD card in USB
mass-storage mode. Safely eject the volume, then leave mass-storage mode before
launching it from the launcher. Install at the default offset zero until P2
package relocation checks are complete.

The screen must show `PASS`, mask `7F`, and an advancing frame count. The mask
checks ordinary initialized/zeroed data, HOT_DATA/HOT_BSS, D2_DATA/D2_BSS, and
heap growth to its limit, failed overflow/underflow/extreme requests, and break
restoration. It then dirties all six startup values. Exit with HOME and relaunch:
the same checks must pass again. Current firmware HOME/menu/API exit resets the
device, so this validates a warm-reset relaunch with retained app SRAM. A
same-boot application switch remains a separate lifecycle check.
Buttons accumulate in `Seen`; move the joystick
and observe both coordinates. Battery telemetry should remain stable. Visual
telemetry is evidence of activity, not proof of analog calibration accuracy.

SWD symbols `p1_pass_mask`, `p1_frames`, and `p1_seen_buttons` expose the same
results without relying on UART wiring. Compare firmware fault registers and
heap break before/after both launches. Retain screenshots and logs with the
firmware/template commit identities; report unperformed checks as pending.

This optional app uses text and primitive drawing only. Metadata placeholder
sprites still use the current packager's defaults; their format validation
belongs to P2 and is not certified by the memory mask.
