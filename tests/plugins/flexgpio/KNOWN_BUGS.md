# Current-source validation - 2026-12-28

Rechecked original plugin 26b74862468654b29b231e1c23bf0987768d11ba against CORE
bf39ad25b71159b59b8ad602e3c36f0767b57b48. All 32 local sanitizer cases classify:
27 clean, three known recovering diagnostics and two known assertion failures.
The assertions and four exact diagnostic entries below remain applicable.

The updated host supplies MCU exception state, startup/reset/delayed tasks and
the current I2C bootloader/application protocol. Actual locked firmware bytes
are embedded as generated host C data because the original assembler is ELF-only.
Every transmitted load address, length and payload is checked against that image;
execution of the expander MCU firmware is not claimed. Application packets echo
the IRQ configuration masks. Communication loss now remains latched until a soft
reset reloads and configures the expander; existing recovery assertions follow
that public reset path. A new interrupt-output case verifies no I2C writes occur
in IRQ context and that one foreground transfer sends the latest output state.
Periodic delivery is simulated; hardware timing and the real core reset loop
remain outside this component fixture.

# Known assertions - 2026-10-24

FlexGPIO source bc8dab40162b49718179bffe973c4533fc73436f, original flexgpio.c.
- a3_edge_callbacks: disabling a registered IRQ with IRQ_Mode_None/NULL clears the
  callback but returns false, so callers cannot observe successful deconfiguration.
  Correct true-result assertion remains. Other rising/falling/change controls pass.
- a3_pull_mode_rejection: PullMode_UpDown is outside the advertised pull-up capability;
  digital_in_cfg skips the unsupported operation but still returns true. Correct
  rejection assertion remains. Supported input configuration controls pass.
Remove only each resolved exact WILL_FAIL/known_bug label and its entry after repair.

# Scoped Clang callback diagnostics

Four cases invoke original digital_in_cfg/digital_out_cfg through public xbar.config.
CORE declares its parameter as the GNU transparent union xbar_cfg_ptr_t; the plugin
registers a specific member-pointer signature. Clang accepts that extension but its
function-type sanitizer reports the differing signatures at the call. This is
recorded separately from functional defects; it does not establish an exploitable
failure or a board malfunction. The exact test/file/line/function/type messages are
listed in known_sanitizer_diagnostics.json. Three assertions pass with diagnostics;
the pull-mode regression reproduces both an assertion failure and the diagnostic,
counted once. No sanitizer is disabled. Changed/missing/unrelated diagnostics make
the strict report fail. If callback/API compatibility changes, remove/update only
its resolved exact manifest entry and known_sanitizer_bug label after review.

# Scope

Thirty-one original-source cases use real CORE driver-option/type declarations for
three-axis operation and six-axis registration/value/failure controls. Public registered digital
bank descriptors are captured; full CORE ioports remapping/claim aggregation is not
executed. Host I2C packets, task delivery, MCU IRQ/claim callbacks, persistence and
alarm requests are explicit simulations. Public pin metadata/callbacks configure
supported operations; private state is untouched. Tests cover wire byte order,
inversion, input snapshots/edges/waits, failure alarms and pin enumeration. Saved
public get_value/set_value descriptors cover every physical pin map. New normal
I2C failure/recovery cases retain snapshots without false edges and verify the
startup configuration-send alarm; these cases need no sanitizer allowance. Original
assignment-condition and const-field initialization warnings remain visible under
narrow source-only warning rules; fixtures stay strict. Full-controller integration,
multiple port-bank offsets, no-IRQ configuration and physical expander timing remain.
Batch41 adds public input/output function assignment and abort during all four
edge/level wait modes for three/six axes. Cancellation preserves the installed
change callback/user-port mapping; a later edge still dispatches. Virtual delays
and realtime requests are counted; no controller scheduler timing is claimed.
