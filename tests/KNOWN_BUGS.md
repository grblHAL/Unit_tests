# Known CORE issues and coverage gaps

When updating the tested core, run the regressions before removing exceptions.
For a fixed defect, keep its regression test and remove its CMake `WILL_FAIL` and
`known_bug` properties so it becomes an ordinary passing test. Record the fix date
and core revision in the cleanup commit message, then delete the resolved defect
section from this file. Each entry links its reproduction and identifies any exception.
New memory or compile failures can remain unsuppressed; being documented here
does not by itself make a red run acceptable.
All expected-failure blocks live in [known_bugs.cmake](known_bugs.cmake), so
adding host configurations does not move the linked exceptions.
For memory defects, also replace the diagnostic-wrapper registration with a direct
executable test; the fixed test must pass under sanitizers. For feature compile
defects, remove the diagnostic matcher and retain an ordinary successful compile
check. Recovering sanitizer diagnostics have a separate, narrowly scoped
[manifest](known_sanitizer_diagnostics.json); remove its linked entries when fixed.

Remaining exceptions are validated with the selected source revision recorded in
[PROGRESS.md](PROGRESS.md). Fixed entries and their allowances
are removed; their regression assertions remain ordinary tests.
Source links identify the revision used for the described code and reproduction. CI can test
a newer revision; a fixed regression forces review and cleanup of its exception.

Storage-write failure handling is a **low-priority maintainer TODO**, documented
in [storage write-failure policy](TODO.md#storage-write-failure-policy), including
its observations, existing test exceptions and cleanup links. It is not a
settled requirement to retry physical writes a specific number of times.

## RTCP configuration cannot compile after homing callback API change

Confirmed 2026-12-28 on clean grblHAL/core
`bf39ad25b71159b59b8ad602e3c36f0767b57b48`, Windows Clang 23.1.3.
The public homing validator now returns an axis mask, but
[RTCP's validator](https://github.com/grblHAL/core/blob/bf39ad25b71159b59b8ad602e3c36f0767b57b48/kinematics/rtcp_ac.c#L515)
still declares a bool result while returning the cycle structure at line 517.
Assignment to the changed callback type at line 549 is also incompatible.
This is an original-source compile error, independently reproduced by building
host_core_rtcp before any RTCP test assertions. No firmware source is patched.

[CMakeLists.txt](../CMakeLists.txt) detects the mismatched public/source signatures
and retains all 39 RTCP/boot-RTCP runtime case files without registering runnable
executables that cannot build. Those assertions and their coverage are explicitly
unvalidated. The separate feature_compile.rtcp_ac_configuration check compiles the
actual original translation unit with its supported five-axis AC configuration.
Only the exact returning-structure-as-bool diagnostic at rtcp_ac.c:517 and the
optional incompatible assignment at line 549 are accepted by
[check_rtcp_compile.py](../scripts/check_rtcp_compile.py), under
WILL_FAIL/known_bug/known_compile_bug. Unrelated errors, changed locations,
compiler failures and unexpected successful compilation fail the check.

After an upstream signature repair, CMake automatically restores the runtime
registrations and uses an ordinary successful feature compile. Run all retained
RTCP tests, full GCC/Clang sanitizer suites and coverage, then remove the obsolete
signature detection, matcher/helper test and this section. Keep the feature
compile and all correct runtime assertions, including the updated mask checks.

## Additional PWM spindle is not initialized off before the primary job

Confirmed 2026-11-24 on CORE `a53a16a4d756f12a27006152ba3a99b5ec46b2c7`
with Windows Clang ASan/UBSan. The existing
[boot regression](cases/boot_multi_spindle/additional_pwm_without_config_callback_starts_off_and_preserves_primary_job.c)
registers two PWM drivers without optional configuration callbacks. At the first
primary M3, the additional spindle has received no off write. The retained
assertion requires that initialization before starting the job; later assertions
are not reached. This is host callback evidence, not an electrical measurement.

[Registration](https://github.com/grblHAL/core/blob/a53a16a4d756f12a27006152ba3a99b5ec46b2c7/spindle_control.c#L185)
now comments out the startup task for additional PWM spindles. Primary-only boot
and registered-default selection controls pass. Remove this test's entry from
the opening regression list in [known_bugs.cmake](known_bugs.cmake) and this
section once the unchanged off-before-start assertion passes under sanitizers.

## Failed secondary spindle configuration stops the running primary

Confirmed 2026-11-24 on the same CORE revision with Windows Clang ASan/UBSan.
[Regression](cases/multi_spindle/failed_secondary_configuration_leaves_slot_free_and_primary_running.c)
starts the primary at 3000 RPM, then attempts to enable a secondary whose
configuration callback returns false. The secondary remains unavailable, but
the primary receives an off command before the failed configuration. Its
output-preservation assertion fails; subsequent recovery assertions are unvalidated.

[Activation](https://github.com/grblHAL/core/blob/a53a16a4d756f12a27006152ba3a99b5ec46b2c7/spindle_control.c#L108)
calls gc_spindle_off before configuration succeeds. Keep the correct state and
RPM assertions. Remove the named opening-list exception in
[known_bugs.cmake](known_bugs.cmake) and this section after the full regression
passes without an exception. No CORE source was changed.

## Modbus statistics omit the no-reply connection warning

Confirmed 2026-11-24 on the same CORE revision with Windows Clang ASan/UBSan.
The existing [never-connected](cases/modbus_rtu/sender_statistics_explain_device_that_never_replied.c)
and [lost-connection](cases/modbus_rtu/sender_statistics_explain_connection_lost_after_valid_reply.c)
regressions use a real registered RTU transport and a blocking timeout, then
query `$MODBUSSTATS`. Timeout handling completes, but the expected distinguishing
connection warning is absent.

The initially false no_rx flag is only AND-assigned in the
[blocking timeout](https://github.com/grblHAL/core/blob/a53a16a4d756f12a27006152ba3a99b5ec46b2c7/modbus_rtu.c#L317)
and [asynchronous timeout](https://github.com/grblHAL/core/blob/a53a16a4d756f12a27006152ba3a99b5ec46b2c7/modbus_rtu.c#L254)
paths. Both warning assertions remain correct. Remove their two opening-list
exceptions in [known_bugs.cmake](known_bugs.cmake) and this section when both
tests pass normally. No transport lockup or hardware failure is claimed.

## Delta manual-reference jog differs in Windows Clang coverage

Observed 2026-11-24 on CORE `a53a16a4d756f12a27006152ba3a99b5ec46b2c7`.
The existing [manual-A-first regression](cases/boot_delta_aux/manual_a_before_xyz_home_allows_mixed_soft_limited_jog.c)
passes Windows Clang ASan/UBSan, including its exact pulse and endpoint checks.
The same compiler's non-sanitized coverage build reproducibly rejects both
subsequent valid jogs with error15. It retains A=5 steps (0.0625 mm), outside
its reported [-10,0] envelope, instead of completing the -1 mm auxiliary jog.
This difference also reproduces when the executable runs alone.

The [delta homing position callback](https://github.com/grblHAL/core/blob/a53a16a4d756f12a27006152ba3a99b5ec46b2c7/kinematics/delta.c#L523)
sets XYZ regardless of the requested cycle and does not reference A. That is
relevant to the existing auxiliary-homing defects below; the reason the two
instrumentation modes differ has not been established. Do not infer a platform-
independent failure or a new source change from this observation.

The correct assertions and diagnostics remain intact. A single named exception
in [known_bugs.cmake](known_bugs.cmake) applies only to MinGW Clang coverage.
Sanitizer and other compiler/platform configurations remain ordinary tests.
Remove that complete conditional and this entry once the same coverage build
passes all pulse/endpoint assertions without an exception.

## Acknowledged tool-zero G43 retains the previous tool offsets

Confirmed 2026-10-24 on clean CORE `2e165a1ac4c74be8e68971972c6577775d856b05`.
The existing asynchronous changer fixture first completes `T1M6G43H1` through
public cycle-start acknowledgement and applies its table offsets (2,3,4 mm).
`T0M6G43` then defers tool0's zero table offsets while waiting. After the same
public acknowledgement, the current tool becomes0 and the change notifications
complete, but the old offsets remain (2,3,4 mm). No motion or physical collision
claim is made. The immediate `G49` recovery correctly clears all three offsets.

[Regression](cases/gcode/m6_unloading_tool_with_g43_clears_previous_offset_after_sender_ack.c)
retains the correct zero-offset assertion after checking both change callbacks,
idle state, released change flag, zero table entry and successful G49 recovery.
The failure is deterministic with no sanitizer diagnostic. Exactly one named
`WILL_FAIL`/`known_bug` entry applies in [known_bugs.cmake](known_bugs.cmake).
The omitted-H tool1 control passes using the same driver and public handshake.

Source: [deferred selection](https://github.com/terjeio/grblHAL_core/blob/2e165a1ac4c74be8e68971972c6577775d856b05/gcode.c#L4310)
stores pending0, but [completion](https://github.com/terjeio/grblHAL_core/blob/2e165a1ac4c74be8e68971972c6577775d856b05/gcode.c#L996)
applies offsets only for pending values greater than0. Review valid tool0 versus
the -1 sentinel during acknowledgement; CORE is not changed here. Once fixed,
retain the regression, remove its exact allowance and delete this entry after
sanitizer validation confirms offset application and recovery.

## Pendant release fails to restore a network-only controller's null console

Confirmed 2026-10-24 on clean CORE `2e165a1ac4c74be8e68971972c6577775d856b05`.
A controller uses the public null console as its base, connects then disconnects
a network client, and enables a registered serial pendant. Disabling pendant
control returns success and clears `sys.mpg_mode`, but does not restore the
original reader/writer, clear `hal.stream.state.is_mpg`, disable pendant RX or
restore its previous realtime handler. The pendant remains attached while the
public system mode says control has been released. No unintended motion is
claimed; the regression does not send motion through this mismatched state.

[Regression](cases/stream/mpg_disable_after_network_disconnect_restores_null_console.c)
uses `stream_null_init`, normal connect/disconnect, real pendant registration
and public enable/disable calls. Before its final correct restoration assertions,
an independent network reconnect and output check succeed. Raw sanitizer run
logs `reader=0 writer=0 mode=0 rx=0 handler=0`, without sanitizer diagnostics.
Existing serial-base pendant-release and network-only reconnect controls remain.

Cause: [stream.c829-850](https://github.com/terjeio/grblHAL_core/blob/2e165a1ac4c74be8e68971972c6577775d856b05/stream.c#L829)
uses `org_stream.type == StreamType_Null` as the empty-backup marker, although
`StreamType_Null` is also a valid original console. The disable guard at847
therefore skips restoring a legitimately saved null stream.

Suggested maintainer repair: track whether a stream backup exists separately
from its stream type, and restore valid null-console backups through the same
handler/RX restoration path. No CORE change is included here.

Exception: one exact `WILL_FAIL`/`known_bug` entry in
[known_bugs.cmake](known_bugs.cmake). Remove only that entry when the unchanged
regression passes; retain serial, null-console, reconnect and pendant controls.
No sanitizer allowance is added. Raw evidence:
`build-asan/batch74-null-console-release-raw-results.xml`.

Upstream b01f481 retest2026-10-24 restores reader, writer, mode and realtime
handler, but pendant RX remains enabled (rx=0 in restoration diagnostic).
The correct receiver-restoration assertion still fails. Keep the allowance
for this remaining observable release failure.

## Supported 32-channel free-port scan reads beyond its map

Reconfirmed 2026-10-24 on clean upstream CORE `b01f481072edecac33d5e40c25869359a5b3fa1f`.
The public full-bank regression still reaches index32 when a free-port query
searches for the terminating null pin; ioports.c696 reads map[32] before
validating that index. UBSan reports index32 out of bounds for uint8_t[32].
The same upstream update repaired signed input/output bus-mask shifts. Those
obsolete diagnostic patterns are removed; only the exact remaining bounds
pattern is allowed in known_sanitizer_diagnostics.json.

[Regression](cases/ioports_32/full_bank_registers_p31_and_routes_highest_channels.c)
retains correct channel31 registration, counts, ownership and routing assertions.
Its affected-module output is in upstream-b01-affected-raw-results.xml. Keep the
single known_sanitizer_bug label until the unchanged regression has no bounds
diagnostic; then remove its manifest entry and this section. No CORE edits.

## Device open allocation failure leaves the UART reserved

Confirmed 2026-10-23 on clean CORE `2e165a1ac4c74be8e68971972c6577775d856b05`.
A registered UART is claimed normally, then the file-wrapper calloc fails during
public `vfs_open("/dev/uart2", "w")`. Open returns NULL, but retry after allocator
recovery also returns NULL without reclaiming or returning a usable file. A
separate registered UART still opens, writes and closes normally. This is a
failed-open resource reservation, not a communication failure on other devices.

[Regression](cases/fs_device/open_allocation_failure_releases_device_for_retry.c)
injects exactly one scoped calloc failure and retains the correct non-NULL retry
assertion. Raw ASan/UBSan execution reaches that final assertion without any
sanitizer diagnostic; earlier allocation-count, claim-count and independent UART
controls pass. One exact WILL_FAIL/known_bug allowance is registered in
[known_bugs.cmake](known_bugs.cmake); no diagnostic suppression is needed.

Cause: [fs_device.c116-122](https://github.com/terjeio/grblHAL_core/blob/2e165a1ac4c74be8e68971972c6577775d856b05/fs_device.c#L116-L122)
sets `state.passthru` before allocating the returned file. On allocation failure
that reservation remains set, so the next open rejects at117. There is no returned
file for the caller to close and release. Suggested maintainer fix: reserve only
after successful allocation, or roll back the reservation when allocation fails.
CORE is unchanged here. Once corrected upstream, remove this one allowance and
retain the passing retry and independent-device assertions.

## Combined broadcast M48 leaves both spindle speed overrides disabled

**Confirmed:** 2026-10-23, clean CORE `50f38659db7b22f4689f3654df2d110d992bcc95`.
Normal same-block spindle/override commands expose the broadcast path:
M3M49$-1 starts both enabled spindles and disables their overrides correctly.
M3M48$-1 is also accepted, reenables feed override, but leaves both spindle speed
overrides disabled. Programmed3000/7000RPM at110/120% should become3300/8400;
actual driver outputs remain3000/7000, with both disable flags set. Stored
percentages remain110/120; the third registered but unenabled driver is untouched.

[Correct regression](cases/multi_spindle/broadcast_spindle_start_with_m48_restores_both_speed_overrides.c)
uses registered drivers and public parser/override APIs. It verifies broadcast
start/direction, unchanged percentages and no unused-driver calls before the
correct enable/output assertions. [M49 control](cases/multi_spindle/broadcast_spindle_start_with_m49_disables_both_speed_overrides.c)
passes and also reenables only the secondary through public M51P1$1.
Existing standalone M48 positive controls remain ordinary passing tests.
Raw evidence: build-asan/batch74-broadcast-override-raw-results.xml.

Cause: [M48 broadcast loop](https://github.com/terjeio/grblHAL_core/blob/50f38659db7b22f4689f3654df2d110d992bcc95/gcode.c#L2689)
sets spindle_rpm_disable bits with bit_true; the single-spindle branch clears
them with bit_false. Preserve broadcast selection while clearing the requested
disable bits. One exact named WILL_FAIL in known_bugs.cmake; no sanitizer
allowance or CORE edit. When fixed, retain the regression, remove its exception
and delete this entry. This is an ordinary accepted command combination, not a
saturated scheduler or timing-window proposal.

Upstream b01f481 retest2026-10-24: both disable bits now clear, but the
secondary output remains7000 instead of8400 while primary reaches3300. The
same correct output assertion still fails; retain the exact allowance until
both driver outputs match their restored overrides.

## Known coverage gaps

These are tracked placeholders for missing or inaccessible implementation, not
executable bug reproductions. They are **known uncovered**, not covered code.
They do not create synthetic CTest failures, increase test counts, exclude source
or change the coverage denominator. Existing public rejection tests still run.
`WILL_FAIL` is reserved for a runnable regression with a meaningful assertion.

**Measured:** 2026-10-24, clean Terje `2e165a1ac4c74be8e68971972c6577775d856b05`.
The successful [exact-source report](https://github.com/petervanderwalt/Unit_tests/actions/runs/40074304720)
measures 17,483/17,756 lines (98.46%) and 12,737/13,834 branches (92.07%).
The 273 uncovered lines include the following known gaps; this table does not
claim that every remaining line is unavailable. See the complete measured
[line/branch inventory](COVERAGE_GAPS.md) before selecting the next workflow.

| Region | Status and evidence | What makes it testable |
|---|---|---|
| VFS lookup/rename residual guards | Two native routing guards: valid chdir lookup returns cwd/root; cross-mount rename rejects before its second notification. Separate NULL-path fallbacks remain unclassified. [Source audit](TODO.md#verified-residual-guards-vfs-lookuprename-and-virtual-parameter-root). | Upstream changes lookup or cross-mount rename semantics. |
| G84 helper flag guards | Six false arms are unreachable: both private helper call sites pass every flag enabled. [Caller audit](TODO.md#g84-private-override-helper-flag-guards). | A supported caller uses partial flags. Saved disabled-policy behavior is separately tested. |
| Tab-setting datatype default | All declared public datatypes are handled; Int8/Int16 normalize to Integer. [Source audit](TODO.md#tab-setting-metadata-default-datatype-arm). | A new valid datatype reaches the formatter. |
| Virtual-parameter empty-list registration | Built-in `_value`/`_value_returned` nodes keep the list nonempty. [Source audit](TODO.md#verified-residual-guards-vfs-lookuprename-and-virtual-parameter-root). | A supported lifecycle permits an empty list. |
| Wall-plotter homing helpers | Unimplemented public workflow. [home_machine](https://github.com/terjeio/grblHAL_core/blob/68eba7906ba60d66c8b55c4adc90cd5e85b5a828/kinematics/wall_plotter.c#L301) warns and returns false; [existing rejection test](cases/wall_plotter/unsupported_homing_reports_warning.c) passes. The report has 56 uncovered helper lines. | Implement public homing and define its reference/endpoint contract; then test actual motion through that entry point. |
| Native rigid tapping and its downstream execution | Unimplemented extension. [mc_rigid_tapping](https://github.com/terjeio/grblHAL_core/blob/68eba7906ba60d66c8b55c4adc90cd5e85b5a828/motion_control.c#L793) is a weak TBC stub returning unsupported. | The real parser/stub rejection path now has a [ordinary rejection regression](cases/spindle_sync/unsupported_rigid_tapping_preserves_position_and_next_supported_sync_move.c). Native geometry still needs a supported implementation, then encoder/spindle synchronization, reversal and physical endpoint tests. |
| Auxiliary open-drain setting handlers | Inaccessible setting. [Public registration](https://github.com/terjeio/grblHAL_core/blob/68eba7906ba60d66c8b55c4adc90cd5e85b5a828/ioports.c#L1449) is commented out; [existing setting-disabled test](cases/ioports/open_drain_setting_is_not_exposed.c) passes. | Expose the setting upstream; test public write/readback, persistence and driver effect. |
| Timezone setting availability | Inaccessible setting. [Registration](https://github.com/terjeio/grblHAL_core/blob/68eba7906ba60d66c8b55c4adc90cd5e85b5a828/settings.c#L2494) is commented out. | Expose it upstream and define accepted units/range before public setting tests. |
| Stale setting getters/availability and closed-loop group arms | Unreachable through current registry: registered getters bypass the old cases, some settings have no availability callback, and the closed-loop group is not registered. See [detailed registry audit](TODO.md#remaining-coverage-unexposed-settings-and-parser-branches). | Update the registry or remove obsolete implementation upstream. Test the public behavior if exposed; never install a fake registry entry to hit a private case. |
| Plugin-induced N/A setting listing | Public registration rejects a null value pointer before linking the provider. See [registration/listing audit](TODO.md#settings-list-na-fallback-cannot-be-reached-by-a-valid-plugin-descriptor). The actual rejection and corrected retry have an executable test. | Reassess if public descriptor rules change; do not corrupt registered metadata to enter the fallback. |
| Parking restore restart flag | The only setter of restoring runs after the handler changes to state_await_resumed; door events use its restart path. [Handler audit](TODO.md#parking-restore-restart-flag-and-callback-handler-ordering). | Upstream changes restore/event handler ordering. Real repark and second-resume completion remain tested. |
| Delayed-task fallback search | Defensive/unreachable under supported single-core IRQ masking: task_get_due returns the selected head with IRQs still masked. See [atomic-selection audit](TODO.md#delayed-task-fallback-after-atomic-selection-68eba79). | Reassess if the selection/concurrency contract changes; retain the passing public interrupt/cancellation regressions. |
| Post-reader NaN rejection | Expression reader rejects NaN before this guard; explicit valueless-word NaN is excluded by its M-code type condition (gcode.c1470-1471). See [reader audit](TODO.md#parser-post-reader-nan-guard-audit---2026-10-22). | Revisit if reader or valueless-word contract changes; retain raw coverage. |
| M6 check-mode message cleanup | Historical guard audit applies to the earlier source. Upstream2e165a1 moves check-mode message cleanup outside the execution-only arm. | Existing M6 check-mode control passes. Current-source normalization still preempts message allocation; see the updated routing review in TODO. |
| M48/M49/M51 broadcast override arms | Unreachable through current parser addressing rules; ordinary blocks reject the unused/invalid dollar selector before these arms. See [parser audit](TODO.md#remaining-coverage-unexposed-settings-and-parser-branches). | Define and expose broadcast syntax upstream, then test observable output of every enabled spindle. |

Pending contract questions, including G70-G72 execution/reporting and G76 main
taper, remain in [TODO.md](TODO.md). They cannot become asserted failures until
the required behavior is settled. Move a gap to an executable regression when
it becomes publicly reachable, or to a confirmed defect entry when a supported
workflow demonstrably fails. Retain raw coverage throughout.

## Using the suggested fixes

Each **Suggested fix (proposal)** below is based on source inspection of the
revision linked in that entry. These are review suggestions, not applied or
runtime-verified patches. Check the linked revision and current code before
applying a suggestion. Snippets show the relevant edit, not complete
patches, unless stated otherwise.

Apply a proposal in a separate core checkout, select that checkout as the test
source using the README instructions, and run the linked regressions and related
module tests under sanitizers. A correct fix makes an expected-failure test turn
red because its exception is now obsolete. Follow the entry's cleanup links:
remove the allowance, replace diagnostic wrappers with direct tests where needed,
keep the regression assertions, and delete the resolved entry. Then run the full
suite and strict diagnostic summary before committing. Multiple defects can
block the same test; remove only allowances whose underlying faults are fixed.

## Fallback getcwd does not preserve the frontend current directory

**Marked known:** 2026-10-14. **Reconfirmed:** 2026-10-22, Terje fab8d1c.
Mount `/store` without fgetcwd and change to `/store/dir`. The frontend must
report `/store/dir`; older source duplicated the prefix, while the current
[fallback](https://github.com/terjeio/grblHAL_core/blob/7a6a432eaf78e028b81ff3a5f9804e14519f5f01/vfs.c#L590-L616)
uses `/` and loses the subdirectory. The ordinary regression reproduces the
assertion failure after the independent string-allocation crash was fixed.

**Regression:** [frontend getcwd](cases/vfs/getcwd_without_backend_handler_preserves_mount_prefix_once.c).
**Control:** [backend-local getcwd](cases/vfs/getcwd_with_backend_local_directory_prefixes_mount_once.c).
**Cleanup:** remove this named block in [known_bugs.cmake](known_bugs.cmake),
retain the correct assertion and control, then delete this entry once fixed.
**Suggested fix for Terje (not applied):** use the cached absolute frontend path
when no backend callback exists; prefix only a backend-local path.


## Hidden files in a visible mount remain accessible by relative path

**Maintainer contract clarified 2026-10-23:** hidden files require a full path.
CORE51b58594 now rejects CWD into hidden mounts; the two unchanged directory
regressions pass under sanitizers and their allowances were removed. Explicit
full-path reads remain passing controls. The separate mixed-mount file issue
below remains outstanding; no caller-identity API is assumed.

**Full-path-only file reproduction,2026-10-23, CORE50f3865:**
[Hidden file in a visible mount](cases/fs_embedded/hidden_file_in_visible_mount_requires_full_path_after_chdir.c)
registers one visible and one hidden asset, changes into the legitimately visible
mount, confirms a relative visible-file read and full-path hidden-file read, then
opens the hidden file by relative name. That last open wrongly succeeds under
the clarified full-path-only contract. One exact WILL_FAIL retains the rejection
assertion; no sanitizer allowance. Raw evidence:
build-asan/batch74-hidden-path-raw-results.xml. Merely blocking CWD into hidden
mounts will not address this mixed visible/hidden mount case. Preserve ordinary
relative visible access and explicit hidden access when fixing it; remove the
allowance once the unchanged test passes. No caller-identity API is assumed.


## Alarm-rejected block prevents closing settings-upload demarcation

**Observed:** 2026-10-22, clean Terje fab8d1c and68eba79.
[Full boot regression](cases/boot/alarm_locked_settings_upload_demarcates_batch_and_keeps_motion_blocked.c)
streams `%`, valid $11, alarm-rejected G91, then `%`. The closing observer
callback is missing: the test fails its two-demarcation assertion. The later
motion-blocking assertions have not executed. Compatibility-zero last_error
gating follows the demarcation alarm bypass. Whether the sender must clear
that error is a pending contract question, not a confirmed firmware diagnosis.
Per requested nonblocking failure handling, retain the correct assertions and
one named WILL_FAIL while Terje confirms the contract. No sanitizer allowance.
Remove it when the agreed public upload workflow passes; see TODO's closing
serial demarcation entry. Full evidence: batch72-core68-delivery.xml.

## Direct modal restore reports compensation that its extension refused

**Confirmed:** 2026-10-22, clean Terje68eba7906ba60d66c8b55c4adc90cd5e85b5a828.
[gc_modal_state_restore](https://github.com/terjeio/grblHAL_core/blob/68eba7906ba60d66c8b55c4adc90cd5e85b5a828/gcode.c#L594-L616)
updates the live cutter-compensation state from the snapshot before calling
cc_enable, then ignores a false return. Public ngc_modal_state_restore therefore
returns true and leaves the parser in G41 even when the extension refused to
leave G40. Ordinary M72 follows the checked block-execution path and correctly
returns Status_GcodeUnsupportedCommand while preserving G40 in the same setup.

**Regression:** [refused direct restore and retry](cases/cutter_comp/direct_modal_restore_preserves_disabled_mode_when_extension_refuses.c).
The existing linked extension fixture first accepts G41.1D6 and M70, then
accepts G40 and its10mm exit. With refusal enabled, M72 is a passing control;
direct restore is invoked through its public API and incorrectly reports side1.
The test records that inconsistency, re-enables the extension, demonstrates a
successful saved-state retry and frees the snapshot before its final correct
assertion. No compensated geometry or physical-controller result is invented.
One named WILL_FAIL/known_bug, no sanitizer allowance. Raw evidence:
batch72-cutter-refusal-raw.xml (result1, parser side1 after refusal).

**Suggested fix for Terje (not applied):** validate/commit cutter compensation
restoration consistently with the checked parser path, retaining the previous
accepted state if the extension refuses and reporting restoration failure.
Preserve successful restore/disable behavior. Remove this allowance and entry
once clean source passes the refusal, M72 control and accepted retry under
sanitizers.

## Asymmetric auto-squaring initial pull-off leaves the secondary motor on its switch

**Confirmed:** 2026-10-22, clean CORE `68eba7906ba60d66c8b55c4adc90cd5e85b5a828`.
[Regression](cases/boot_square/engaged_switches_pull_off_before_independent_motor_homing.c)
boots the four-axis asymmetric Y/A configuration, with both physical switches
engaged, then sends public `$H`. The primary motor pulls away, but the secondary
receives no pulses and remains engaged; homing raises alarm 8 rather than
completing. The same driver and settings with initially clear switches pass
[the independent motor control](cases/boot_square/clear_switches_home_both_motors_independently.c),
including final physical positions Y=80/A=160, released switches, both homed bits,
and no X/Z pulses. Startup alarm 11 is expected before either homing command.
Raw sanitizer evidence: `build-asan/square-engaged-raw.xml`.

`machine_limits.c:616` passes only the auto-squared primary axis to
`limits_pull_off`. Its kinematics transform creates a secondary target, but
`sys.homing_axis_lock` is still set to that primary-only mask at line 213.
The secondary motor therefore cannot move. The later dual-axis offset path
explicitly adds the asymmetric secondary axis before calling the same helper.

**Suggested fix for Terje (not applied):** include the asymmetric secondary motor
in the initial pull-off lock/motion mask while preserving switch checking and
normal independent homing. Keep the correct regression; remove its exact
WILL_FAIL/known_bug block and this entry once upstream passes under sanitizers.
No CORE edit or sanitizer allowance.

## RTCP rotation at the tool center loses the rotary endpoint

Current CORE bf39ad25b71159b59b8ad602e3c36f0767b57b48 is
[compile-blocked for RTCP](#rtcp-configuration-cannot-compile-after-homing-callback-api-change).
This earlier runtime regression remains retained and awaits retesting after that
separate compile defect is fixed; it is not a current passing runtime result.

**Confirmed:** 2026-10-22, clean CORE `68eba7906ba60d66c8b55c4adc90cd5e85b5a828`.
[Regression](cases/rtcp_ac/rotation_at_tool_center_preserves_requested_rotary_endpoint.c)
enables RTCP through its registered M851 handler with zero rotation centers,
then asks the public segmenter for a C=90 degree move at XYZ=0. The move emits
one segment, but its C endpoint remains0 instead of90. Linear coordinates stay
zero. [Short-move control](cases/rtcp_ac/short_rotary_move_keeps_one_segment_and_exact_endpoint.c)
starts one millimeter off-center and reaches the requested transformed endpoint
in one segment. Existing longer rotary paths continue to exercise interpolation.
Raw sanitizer evidence: `build-asan/rtcp-short-raw.xml` (endpoint assertion).

In `kinematics/rtcp_ac.c`, segment count is based solely on XYZ arc length.
Zero linear distance is clamped to one segment at line308; the sampling cursor
remains0, so the idx==0 branch at line363 chooses s_out=0 before the final-segment
branch can choose1. The commanded rotary delta is therefore discarded.

**Suggested fix for Terje (not applied):** preserve the exact final endpoint for
zero-linear-distance rotary motion, including both rotary axes and subsequent
moves. Keep the correct regression and remove this exact WILL_FAIL/known_bug
block and entry after upstream passes. No CORE changes or sanitizer allowance.

## Failed I/O bank allocation publishes nonexistent ports and reports success

**Confirmed:** 2026-10-22, clean Terje CORE `68eba7906ba60d66c8b55c4adc90cd5e85b5a828`.
[Digital expansion regression](cases/ioports/allocation_failure_digital_bank_preserves_counts_and_allows_retry.c)
starts with two registered inputs/outputs and rejects the new bank's single
calloc. ioports_add_digital returns true and raises both counts to three even
though the provider was not allocated. The [first analog bank regression](cases/ioports/allocation_failure_first_analog_bank_preserves_counts_and_allows_retry.c)
likewise returns true and publishes one input/output without an analog provider.
Both verify the original digital ports still work before the correct failure
assertion. No nonexistent port is dereferenced, so no crash suppression is needed.
Raw evidence: `build-asan/batch73-bank-allocation-raw.xml`.

[Digital registration](https://github.com/terjeio/grblHAL_core/blob/68eba7906ba60d66c8b55c4adc90cd5e85b5a828/ioports.c#L1096-L1128)
and [analog registration](https://github.com/terjeio/grblHAL_core/blob/68eba7906ba60d66c8b55c4adc90cd5e85b5a828/ioports.c#L1061-L1093)
publish counts, maps and bus metadata in _ioports_add before insert_ports calloc.
When allocation fails, neither rolls that state back nor changes the true result.
This also makes a later retry accumulate another set of phantom ports.

**Suggested fix for Terje (not applied):** make provider allocation and public
port publication transactional: reserve the provider before committing maps and
counts, report failure on allocation errors, and release any unused allocation.
Preserve earlier providers, logical routing and settings metadata. Test successful
retry for first and appended banks as well as ordinary I/O ownership/remapping.

Both exact cases have WILL_FAIL/known_bug in [known_bugs.cmake](known_bugs.cmake).
Keep the correct failure/count/retry assertions. The retry assertions currently
follow the first failing success-result assertion and are not yet validated.
Remove both blocks and this entry once upstream passes under sanitizers.
No CORE edit or sanitizer diagnostic allowance applies.

## Large analog PWM request wraps to minimum duty with 16-bit fast integers

Confirmed 2026-10-23 on clean CORE `50f38659db7b22f4689f3654df2d110d992bcc95`,
Windows LLVM/MinGW with `sizeof(uint_fast16_t) == 2`. Public PWM precomputation
at 10 MHz / 1 kHz gives period10000, input range10..110, duty1000..9000.
A request828 should clamp to9000, matching the ordinary upper-clamp contract.
Instead `ioports_compute_pwm_value` casts the scaled65440, adds minimum1000,
then narrows66440 to904 before clamping (`ioports.c:1181`). The resulting
underflow comparison returns minimum1000, turning an over-range request into
low output. The float conversion65440 fits16bits; only defined unsigned
assignment wrapping is involved, and ASan/UBSan emits no diagnostic.

Regression: `ioports.pwm_large_request_clamps_before_minimum_duty_addition_can_wrap`.
Raw evidence `build-asan/batch74-pwm-wrap-raw.xml` records width2/result1000.
Keep the correct9000 assertion. One exact WILL_FAIL applies only when a CMake
compile check proves `UINT_FAST16_MAX == 65535`; wider integer hosts retain an
ordinary test. No sanitizer allowance or source exclusion is used.

Proposed upstream fix: compare/clamp the scaled floating value including minimum
duty before narrowing it, or bound it in a sufficiently wide intermediate.
After repair retain the test and remove its scoped exception and type check.
CORE is unchanged.

## Filename lookup allocation failure returns the previous job path

Confirmed2026-10-23 on clean CORE `2e165a1ac4c74be8e68971972c6577775d856b05`.
Public `vfs_locate_file("panel.nc")` first returns `/panel.nc` from a mounted
root backend. The next lookup for `workbee_panel_fixture_01.nc` needs a larger
path buffer. If that single realloc fails, lookup returns `/panel.nc` without
checking the requested filename with the backend. Failure must not report a
previously located, different file as the requested result.

[Correct regression](cases/vfs/locate_allocation_failure_does_not_return_previous_job_and_allows_retry.c)
first verifies that allocation failure before any successful lookup returns NULL
without a backend lookup. It then checks one failed allocation after the short
successful lookup (two failures total) and no new backend lookup, then restores
allocation and verifies the full new path and successful second stat before
asserting the failed lookup returned NULL. The final assertion fails with the
stale `/panel.nc` result. This proves an incorrect path result; it does not claim
that any caller opened or executed that file. No private VFS state is modified.
Raw evidence: `build-asan/batch74-locate-allocation-raw-results.xml`.

At `vfs.c:912`, failed `strset` skips rebuilding the path. The final return at933
still reads the static path buffer. On this initial static-to-heap growth,
`strset` falls back to its existing static buffer without clearing its old text
when the requested length cannot be met (`strutils.c:385-419`).

Suggested repair for Terje: return NULL immediately when path allocation fails
(or explicitly clear the result), preserving normal search ordering. Retain
all regression/retry assertions; remove the single exact WILL_FAIL/known_bug
block and this entry once the unchanged case passes. No CORE edit or sanitizer
allowance is included.


Upstream b01f481 retest2026-10-24 fixes initial lookup allocation handling,
but a later growth failure after a successful lookup still returns /panel.nc.
Retry succeeds; the final rejected-path assertion remains false. Retain this
exact allowance for stale-path reuse rather than classifying the whole fix done.

## Manual auxiliary homing rewrites stationary delta joint coordinates

Confirmed2026-10-24 on clean CORE `2e165a1ac4c74be8e68971972c6577775d856b05`,
supported four-axis delta configuration with three automatic XYZ home switches
and a manually referenced auxiliary A axis. Complete actual XYZ homing, enable manual
homing with the public $22 setting, then issue $HA. Both homing events succeed
and the homed mask becomes15. No motor pulse occurs during manual A referencing,
but all three stored delta joint counters change from0 to-6 steps at1000steps/rad.
A remains at its manually supplied zero.

[Regression](cases/boot_delta_aux/manual_auxiliary_homing_preserves_delta_joint_coordinates.c)
keeps the correct assertion that selecting A must preserve the other three joint
coordinates. Physical pulse counts, automatic XYZ homing, manual A completion,
parser response and absence of command errors are checked before that assertion.
Raw ASan/UBSan evidence: `build-asan/delta-manual-a74-raw-results.xml` reports
`joint0/1/2 before=0 after=-6`, then fails coordinate preservation. This coordinate-preservation
case has its own exact WILL_FAIL/known_bug; no sanitizer allowance or CORE edit.

Native manual homing in motion_control.c marks only the selected manual axis and
calls kinematics.limits_set_machine_positions with that cycle. Delta's callback
at kinematics/delta.c527 ignores its cycle argument and unconditionally rewrites
XYZ using machine.home_angle. A manual A reference therefore changes unrelated
joint coordinates after the previous real homing callback updates that angle.
Suggested upstream repair: honor the selected axis mask and establish auxiliary
coordinates without rewriting stationary XYZ. Keep the unchanged assertion;
remove this entry and its exact allowance once it passes.

The [independent auxiliary retry regression](cases/boot_delta_aux/manually_homed_auxiliary_axis_rejects_outside_jog_and_allows_inside_retry.c)
uses the same real homing sequence, enables $20, verifies that A999 rejects with
TravelExceeded, then requires A-1 to succeed inside the configured[-10,0] travel interval. Current
CORE rejects both jogs: five success acknowledgements instead of six, A remains0
and no A pulse occurs. Every input receives a terminal response and $G remains
usable. Raw evidence: `build-asan/delta-manual-a74-retry-raw-results.xml`.
This second correct outcome has one separate exact WILL_FAIL; its required80
A pulses and-1 parser/physical endpoint assertions remain. The XYZ coordinate
rewrite is directly established; the retry is a separate observed consequence
of this sequence, not a claim that every auxiliary rejection has the same cause.


## Delta soft limits reject a valid cut when a homed auxiliary axis is stationary

Confirmed2026-10-24 on clean CORE `2e165a1ac4c74be8e68971972c6577775d856b05`.
Manually reference A before actual XYZ homing so the separate post-XYZ manual
reference defect is avoided. All four homed bits come from public commands.
A remains at0 inside its configured[-10,0] interval. A normal1mm vertical cut
works with soft limits disabled. Enabling $20 then incorrectly raises SoftLimit
for the next valid1mm vertical cut, despite the auxiliary axis remaining stationary.
The independent mixed-jog control reaches X100/Z-300/A-1 with the same homed
configuration and soft limits enabled.

[Correct regression](cases/boot_delta_aux/valid_cartesian_cut_with_stationary_homed_auxiliary_axis_does_not_raise_soft_limit.c)
requires the first cut to complete, then retains the correct no-false-alarm and
second-cut endpoint assertions. Its public realtime exit only releases the
critical alarm loop for diagnosis; it does not make the alarm acceptable.
Initial raw ASan/UBSan evidence: `build-asan/delta-aux-cut74-raw-results.xml`
reports `soft_limit=1 acks=5 A=0 XYZpulse0=98/98` for the original isolated cut.
Only this exact case is WILL_FAIL/known_bug, with no sanitizer allowance.

G-code4036 leaves target validation pending when soft limits are enabled.
Delta's segmenter passes inverse-transformed motor coordinates to its travel
checker. At delta.c619 the auxiliary check forwards is_cartesian=false to the
original Cartesian checker, which returns false whenever that flag is false
(machine_limits.c698). Auxiliary coordinates themselves are pass-through axes;
forwarding the delta XYZ frame flag makes every such auxiliary check reject.
Suggested upstream repair: check pass-through auxiliary axes in their Cartesian
frame while independently checking transformed XYZ. Preserve the ordinary-cut
and working mixed-jog controls; remove this entry and its exact allowance when
the unchanged cut regression passes. CORE remains unmodified.

Strengthened raw control evidence: `build-asan/delta-aux-cut74-control-raw.log`
confirms the first cut completed (XYZpulse0 increases98->108) before the second
cut falsely alarms, with7 acknowledgements and A0. Classified four-case evidence
is `build-asan/delta-aux74-classified-results.xml`; the independent mixed-jog
control passes with physical/logical motor agreement and a non-cuboid endpoint.
