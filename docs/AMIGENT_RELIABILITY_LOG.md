# Amigent reliability log: DefIconsCLI integration

This log separates DefIconsCLI results from Amigent transport and emulator
infrastructure results. A communication failure is not classified as a
DefIconsCLI crash or test failure unless independent command, screen, task or
output evidence establishes one.

## 2026-11-27 SAVE Phase 1 cleanup incident

The isolated cross-volume SAVE matrix completed and its native logs were
downloaded. During restoration, an exact-path recursive
`Delete RAM:DefIconsCLI-A600-SAVE-Phase1-20261127-Active ALL FORCE` command
triggered a Workbench Software Failure (`8100 0005`, task `40000028`). The
first delete pass had already reported a read-protected fallback file; the
retry left `amigentd` unavailable.

This is an AmigaDOS cleanup/tooling failure while traversing a disposable
external-hardlink root, not a DefIconsCLI transaction failure. No dismiss,
restart, resume, further delete, or other guest operation was attempted after
the requester appeared. A read-only GDB status showed the emulator CPU running
with `debugger_stopped=false`; this does not establish that the guest task or
control daemon had recovered.

The user confirmed that the emulator had locked up and restarted it. The
subsequent `amiga_status` identified the same WinUAE target and recorded the
new uptime. The reboot cleared the disposable RAM link. The remaining
disk-backed children were then deleted individually, followed by the two empty
workspace roots. Exact listing of both former roots returned object not found.
No recursive deletion was attempted against an external link after recovery.
Installed `ENV:` and `ENVARC:` configuration was verified unchanged after
cleanup:

- `ENV:Sys` retained its six-entry baseline.
- `ENVARC:Sys/def_archive.info` remained 822 bytes.
- both `DefIcons.prefs` copies remained 2,752 bytes with SHA-256
  `3ce79c999844ec6de265c97e050399753a82a2deb70d142e1c12b07e7d8fddba`.

## 2026-11-26 native INI and editor milestone

| Tool | Operation | Result | Classification / recovery |
|---|---|---|---|
| `amiga_status` | WinUAE identity before testing and final state | Identified `WinUAE` at `127.0.0.1`, AmigaOS 3.2, Kickstart 47.111, Workbench 47.5 and 68030/68882; final status remained running. | Reliable identity and final CPU state. |
| `amiga_put` / `amiga_get` | Executable, fixtures and result transfer | Executable and source database copies matched host SHA-256; completed result trees downloaded. | Reliable transfer evidence. |
| `amiga_exec` | 44-case extended suite and follow-up batches | 44/44, 124/124 individual exports, all supported positions, leaf replacement/deletion and five compatibility-policy operations completed with expected outcomes. | DefIconsCLI native evidence passed. |
| `amiga_exec` | CRLF positioned-import script | First invocation reported an AmigaDOS line-ending command failure before the script tests ran. | Test-script format failure. A disposable LF copy completed; this was not a DefIconsCLI result. |
| `amiga_screen_text` / `amiga_ui_tree` / GUI input | Official editor Open, Save As and reopen | Nine database variants opened; original, combined and exact-80 outputs saved and reopened. Downloaded outputs matched source and host INI. | Editor compatibility passed. |
| `amiga_screenshot` / `amiga_ui_tree(pictures=True)` | Visual capture | MCP failed to serialize the returned image type. `pictures=False`, screen text and downloaded binary/INI evidence remained available. | Tool-interface failure; no screenshot-based claim made. |
| ASL requester interaction | Initial malformed Drawer control attempt | Retained text formed an invalid volume name and produced a 48-byte control file after a Volume Request/Program Error. | Excluded from database compatibility evidence. Visible-drawer navigation produced valid 2,752/2,776/2,788-byte files. |

No installed preferences, default icons, recognition rules, assignments,
startup files, guest memory or emulator configuration were modified. Unsafe
128-character editor content was deliberately not opened. Full functional
evidence is in `docs/NATIVE_INI_REGRESSION_REPORT.md`.

## 2026-11-25 BACKUP/RESTORE JIT comparison

| Tool | Operation | Result | Classification / recovery |
|---|---|---|---|
| `amiga_status` | Identify WinUAE before the experiment | Positively identified WinUAE at `127.0.0.1`, AmigaOS 3.2, Kickstart 47.111, Workbench 47.5 and 68030/68882. | Reliable identity; no physical A600 or fleet-wide call. |
| `amiga_loaded` | Pre-run loaded-object inventory | Timed out, then the Amiga daemon became unavailable and the emulator was restarted by the user. | Infrastructure failure; no stress command or disposable write had started. No library-count claim is made. |
| `amiga_status` | Reidentify after restart | Returned the intended clean WinUAE target and configuration. | Reliable post-restart identity. |
| `amiga_job` | CRLF launch script | Execute failed with `bad number` before invoking ARexx or DefIconsCLI. | Script line-ending failure. Rewrote the disposable wrapper with LF and reran. |
| `amiga_job` | 300-cycle ARexx stress job | Native phase log, shell completion marker and output transcript completed at cycle 300 with `RXRC=0`. | DefIconsCLI run passed; 300/300 BACKUP and RESTORE operations. |
| `amiga_get` | Live progress log read | AmigaDOS correctly refused to read the file while ARexx held it for writing. | Expected file-lock behavior. Monitored tasks, screen and job state instead; downloaded the complete log after close. |
| `amiga_screenshot` | Crash-monitoring capture | MCP failed to serialize the returned image type. | Tool-interface failure; no screenshot inspection claimed. Screen-text and Software Failure checks remained available. |
| `amiga_jobs` / `amiga_tasks` | Post-completion state | Job tracker retained job 2 as `running` and one `PIPE` process, but the completion files were closed and no `DefIconsCLI` task remained. Ctrl-C did not clear the stale tracker. | Amigent job/output-pipe cleanup issue, separate from the completed native stress result. |

No installed ENV/ENVARC database, icon, startup file, assignment or emulator
setting was changed by Amigent. The complete evidence is retained under
`test-output/amiga-68000/backup-restore-jit-off-20261125/` and summarized in
`docs/BACKUP_RESTORE_JIT_COMPARISON_REPORT.md`.

## 2026-11-20 positioned-import run

| Tool | Operation | Symptom | Recovery / classification | Outcome |
|---|---|---|---|---|
| `amiga_status` | WinUAE identity | Succeeded and identified WinUAE at `127.0.0.1`, 68030, OS 3.2. | None required. | Reliable; baseline established. |
| `amiga_exec` | FIRST/LAST/BEFORE/AFTER imports | All commands returned `rc=0`; output and final verification passed. | None required. | DefIconsCLI functional tests passed. |
| `amiga_exec` | Native negative and protected-path tests | Expected return code 10 and no rejected output. | Missing outputs and the output directory were checked. | DefIconsCLI safety tests passed. |
| `amiga_put` / `amiga_get` | Fixture/output transfer | Transfers completed with expected byte counts. | Downloaded files were compared with host files. | Reliable for this run. |
| `amiga_ui_tree`, `amiga_screen_text`, `amiga_screenshot` | DefIcons editor original/FIRST/LAST | Hierarchy text and screenshots were available. | None required. | Reliable; three GUI checks passed. |
| `amiga_do` | Open BEFORE output | Timed out while communicating with `amigentd`. | Checked emulator status, reidentified target, checked daemon connectivity, and retried status with bounded attempts. WinUAE was reported running but the daemon port refused connections. No command repetition was attempted. | **Infrastructure failure.** The command's completion is unknown, and BEFORE/AFTER/corrected GUI checks remain outstanding. |
| `amiga_status` | Reconnect after GUI timeout | Connection refused; a later call referred to the separate control endpoint and still failed. | One discovery/reconnect attempt and direct status checks only. | Infrastructure unavailable; stop retry loop. |
| `amiga_restart` / `amiga_power` | Recovery consideration | Daemon unavailable; WinUAE was not started by Amigent and no power control is configured. | Did not alter emulator configuration, assignments, startup files, or installed preferences. | Recovery unavailable without separate authorization/environment repair. |
| Workbench GUI after user restart | Reopen editor through `Workbench/Execute command...` | `amiga_start` and `amiga_exec` still targeted unavailable control port 6800. The normal Intuition/UI channel remained operational. | Used only verified GUI interaction to launch `DH0:Prefs/DefIcons`, inspect requesters, and open disposable files. | Alternative fallback succeeded. |
| `amiga_menu_select`, `amiga_click`, `amiga_screenshot_color` | BEFORE GUI check | Previously timed-out Open had not left a requester/editor state after restart. | Opened `output/before.prefs` and inspected the full `sound` sequence. | Passed: `voc`, `flac`, `wav`. |
| GUI interaction | AFTER GUI check | None. | Opened `output/after.prefs`. | Passed: `mp2`, `flac`, `hsnd`. |
| GUI interaction | Restored/corrected checks | None. | Opened restored and corrected databases; selected FLAC and inspected Advanced Settings. | Passed position and MATCH operand: `Contains "fLaC"` at offset 10. |
| GUI interaction | Delete output check | None. | Opened `output/round-before.prefs`. | Passed: FLAC absent and original `sound` order restored. |
| GUI Save As | Editor round trip | Control/file-transfer channel unavailable, but requester and screen input remained reliable. | Verified the drawer visually, cleared the filename field, saved as `gui-saveas-20261120.prefs` in the disposable output drawer, reopened it, then used Project/Quit. | Editor Save As/reopen passed. Host/CLI post-parse was not available because `amiga_get` still targeted refused port 6800. |
| `amiga_get` | Download GUI Save As output | Connection refused at `amigactld:6800`. | One bounded attempt only; no repeated restart or emulator-control operation. | Infrastructure block only; saved file remains on disk. |
| `amiga_ui_tree` | Final post-test screen check | The previously usable GUI `amigentd:6801` channel refused the connection after testing completed. | No repetition; all planned GUI observations had already been captured. | Late infrastructure failure; no open DefIconsCLI test failure or editor crash was established. |

## Confirmed completed work retained on disk

Workspace: `Work:DefIconsCLI-Position-20261120-1435`

Retained inputs and outputs include:

- `bin/DefIconsCLI`
- `fixtures/DefIconsSetting`
- `fixtures/flac.json`
- `fixtures/flac-corrected.json`
- `output/default.prefs`
- `output/first.prefs`
- `output/last.prefs`
- `output/before.prefs`
- `output/after.prefs`
- `output/round-*.prefs`
- `output/restored-before.prefs`
- `output/corrected-before.prefs`
- `output/corrected-flac.json`
- `output/gui-saveas-20261120.prefs`
- `output/gui-saveas-20261120.json` (requested through Workbench Execute Command;
  host verification remains outstanding until file transfer reconnects)

After reconnection, inspect whether BEFORE was already loaded before repeating
the Project/Open operation. Resume with the next unconfirmed GUI case; do not
redo completed FIRST/LAST/native binary comparisons.

## Outstanding verification

- Native editor proof for a reference sibling containing descendants. Host-side
  synthetic tests already cover this boundary.
- Download, DefIconsCLI parse/export and host comparison of the editor Save As
  output.
- Disk-backed repeated-execution resource measurements.

No installed preferences, default icons, ENV/ENVARC assignments, startup files
or emulator configuration were changed.

## 2026-11-20 replacement milestone attempt

| Tool | Operation | Symptom | Recovery / classification | Outcome |
|---|---|---|---|---|
| `amiga_status` | Verify required WinUAE identity | `amigactld` at `WinUAE:6800` actively refused the connection. | Did not run any guest command or touch the separately registered A600. | Infrastructure unavailable; identity could not be freshly verified. |
| `amiga_find` | Rediscover configured target | Identified `"WinUAE"` at `127.0.0.1`, unchanged. | Kept the configured `127.0.0.1` target; no fleet-wide operation. | Discovery succeeded; daemon remained unavailable. |
| `amiga_status` | One bounded reconnect | The same port-6800 connection refusal recurred. | Stopped after the bounded retry under the established policy. | Native command, GUI, Save As and resource testing are **not tested** for REPLACE. |

The 0.6.0 host suite and 68000 production build completed independently. No
Amiga file, installed preference, icon, assignment, startup file, or emulator
configuration was created or modified during this failed integration attempt.
No DefIconsCLI process was started, so the refusal is not a functional or crash
result.

## 2026-11-20 replacement retry

The configured target recovered and `amiga_status` verified WinUAE at
`127.0.0.1`, AmigaOS 3.2, Kickstart 47.111, Workbench 47.5 and 68030. This was
not the separately registered physical A600.

Using `Work:DefIconsCLI-Replace-20261120-1552`, the 109,020-byte production
68000 executable and fixtures were transferred to disk-backed storage. These
production commands returned `rc=0` and reported hierarchy, position and output
verification passed:

- Insert the FLAC fixture into the archived 124-type database.
- Identical FLAC replacement, explicitly reporting the definition unchanged.
- FLAC MATCH-offset correction from the checked corrected fixture.
- Restore the original FLAC definition by replacement.

All four operations reported 125 original and resulting types and 124 unrelated
records preserved. The corrected/restored leaf remained below `sound`, after
`wav`, with no children.

While uploading additional shorter/longer fixtures, `amiga_put` timed out and
reported that the first operation might still be running. The subsequent
directory listing also timed out, `amiga_status` refused the 6801 connection,
rediscovery still identified WinUAE at `127.0.0.1`, and one reconnect check
again refused the connection. Per the resilience policy, no repeated transfer
or command execution was attempted.

Consequently:

- The four successful native commands above are verified.
- Native downloaded-byte comparison with host reference outputs was not
  completed.
- Native parent, shorter-record and longer-record replacement were not
  completed.
- Official-editor, Save As and 300-cycle resource testing remain unverified for
  0.6.0.
- The refused connection is an Amigent transport failure, not evidence of a
  DefIconsCLI crash.

No installed preference, icon, ENV/ENVARC assignment, startup file, emulator
configuration, or physical A600 state was changed.

## 2026-11-23 REPLACE validation under Amigent 1.5.0

| Tool | Operation | Result | Classification / recovery |
|---|---|---|---|
| `amiga_status` | WinUAE identity | Identified only WinUAE at `127.0.0.1`, AmigaOS 3.2, 68040/FPU, Kickstart 47.111 and Workbench 47.5. | Reliable identity evidence. The 1.5.0 reply did not expose a numeric protocol. |
| `amiga_exec` | Guest daemon version | `Version Workbench:Programs/Amigent/amigentd` returned `amigentd 1.5.0`. | Reliable daemon-version evidence. |
| `amiga_put` / `amiga_get` | Executable, fixture and result transfer | All 11 package files uploaded; each of 10 native preference outputs and five native JSON exports downloaded. | Reliable for this run; no timeout or partial-transfer state occurred. |
| `amiga_exec` | FLAC, parent, root and length operations | Ten generation/restoration commands returned 0 with hierarchy, position and output verification. | DefIconsCLI native behavior passed. |
| `amiga_exec` | Eight failure paths | Every expected rejection returned 10; no rejected output appeared. | Safety and diagnostic behavior passed. |
| `amiga_screenshot` | Direct screen capture | Failed to serialize the returned MCP image type. | Tool-interface failure, not an editor or DefIconsCLI failure. |
| `amiga_ui_tree(pictures=True)` | Gadget capture with pictures | Failed with the same image-serialization error. | Retried successfully with `pictures=False`; the gadget labels remained available through screen text. |
| `amiga_screen_diff(action=save)` | Alternative visual evidence | Saved corrected and restored 640x480 PNG files successfully. | Reliable fallback. Corrected capture shows `Contains "fLaC"` and offset 10. |
| `amiga_menu_select`, screen text, GUI input | Official editor | Opened baseline, corrected, shorter-parent, longer-root, longer-leaf and restored databases. | Editor/file compatibility passed. The implicit `project` root is not selectable in the editor UI, so only its file/hierarchy and byte/JSON evidence were available. |

No Save, Save As or Use action was selected. No guest command or GUI operation
wrote installed preferences, default icons, ENV/ENVARC, assignments, startup
files or emulator configuration. The source database was downloaded after the
failure tests and remained byte-identical to its original hash. A transport
failure did not occur in this validation run. A later completion-time reconnect
was refused by `127.0.0.1:6801` before status or any test command ran; completed
outputs were therefore preserved and compared on Windows instead of repeating
the guest batch.

## 2026-11-23 official-editor Save As completion

The refreshed `amiga_status` result identified the saved `WinUAE` entry at
`127.0.0.1`; `amiga_machines` did not contain an entry literally named
`WinUAE amigent`. `Version Workbench:Programs/Amigent/amigentd` returned
1.5.0. The original database and corrected generated database both showed the
same Advanced Settings button overlap at 640x480; the editor has no window-size
gadget. This was classified as an external editor layout issue because it is
independent of generated recognition content.

Save As succeeded only in the existing disposable output drawer. The generated
`gui-saveas-20261123.prefs` was created, the editor was quit, and the saved file
was reopened successfully. FLAC retained its expected position and offset 10.
`amiga_get` transferred the 2,776-byte result; host SHA-256, byte comparison
and full JSON export all matched the corrected input exactly. Screenshots,
database and JSON evidence were retained under
`test-output\replace-validation-20261123`.

No transport failure occurred during this completion pass. No Save or Use
action was selected, and no installed preference, icon, assignment, startup
file, memory location or emulator configuration was modified.

## 2026-11-23 Priority 4 icon-format batch

| Tool | Operation | Result | Classification / recovery |
|---|---|---|---|
| `amiga_machines` / `amiga_status` | Target identity | `WinUAE` at `127.0.0.1` was the online default; the literal saved name `WinUAE amigent` did not exist. Status matched AmigaOS 3.2, Workbench 47.5, Kickstart 47.111 and 68040/FPU. | Reliable target identity. No A600 or separate `Amiga` request was made. |
| `amiga_mkdir` / `amiga_put` | Disposable package | Harness, LF script and three copied icons were installed under disk-backed `Work:DefIconsCLI-Priority4-20261123`. | Reliable; no installed path was touched. |
| `amiga_exec` | First batch script | `FAILAT 21` failed with `bad number`; the downloaded script text showed Windows CRLF upload. | Test-script line-ending failure. Re-uploaded the same script as LF. |
| `amiga_exec` | Corrected batch | Three harness cases completed with rc 0 and each operation reported PASS. | Native classic, NewIcons and GlowIcon compatibility passed. |
| `amiga_read_text` / `amiga_get` | Native evidence | Log and generated clone/SETICON files transferred to `test-output`. | Reliable. Windows byte and extended-payload comparisons passed. |
| `amiga_status` | Cleanup check | WinUAE remained running after the batch. | CPU state verified. |

The test did not alter assignments, installed ENV/ENVARC icons, preferences,
startup files, guest memory or emulator configuration. Generated evidence was
limited to the fresh disposable Work directory and downloaded test output.

## 2026-11-24 AmigaOS 3.1 floppy-boot attempt

| Tool / evidence | Operation | Result | Classification / recovery |
|---|---|---|---|
| `amiga_machines` / `amiga_status` | Target identity | Confirmed `WinUAE` at `127.0.0.1`: OS 3.1, Kickstart 40.63, Workbench 38.36, 68000/no FPU, 2 MB Chip plus 8 MB Fast. | Reliable target identity. The separately registered A600 was not contacted. |
| `amiga_put` / `amiga_get` | Executable and fixture transfer | Executable and fixture round-tripped with exact byte counts and SHA-256 hashes. | Reliable transfer evidence. |
| `amiga_exec` | LIST and JSON export | All baseline and FLAC read-only commands returned 0; native JSON matched host bytes. | DefIconsCLI database-only behavior passed. |
| `amiga_exec` | CHECK | Native `icon.library` 40.1 opened; database parsing passed, while absent OS 3.1 DefIcons icons produced controlled errors. | Correct environment-specific result, not a complete compatibility pass. |
| `amiga_exec` | Empty database rejection | Guest reset before an application return code was captured. | **Native crash suspected.** No claim was made from transport loss alone. |
| User Workbench capture | Valid IMPORT JSON crash | Software Failure requester showed `Error: 8000 0004` and `Task: 002E52B8`. | Independent evidence of a DefIconsCLI illegal-instruction guru. |
| AmigaDOS RAM script | IMPORT with `Stack 32768` | The guest again became unavailable. | Reproduced native instability; larger inherited stack did not prevent it. No further crash-inducing retries were made. |
| `amiga_status` / `amiga_gurus` / debug log | Post-reset evidence | Target identity returned after recovery, but no prior guru record, debug line or task address survived reset. | Fault code is retained from the user capture, not from Amigent's post-reset history. Exact PC/function remains unresolved. |

The repeated resets cleared the volatile RAM drawer. No installed preference,
default icon, system assignment, startup file, floppy content, guest-memory
location or emulator configuration was changed. The 0.7.0 native offline edit
matrix remains blocked under AmigaOS 3.1 until the fault is localized safely.
