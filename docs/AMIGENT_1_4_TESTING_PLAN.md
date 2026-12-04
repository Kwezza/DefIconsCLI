# Amigent 1.4.0 testing plan and capability report

**Date:** 2026-11-20

**Scope:** Amigent capability discovery followed by bounded AmigaOS 3.2
regression testing of the DefIconsCLI 0.5.0, 0.5.1 and 0.6.0 production
executables.

**Release notes:** [Amigent 1.4.0](https://github.com/akustikrausch/amigent/releases/tag/v1.4.0)

## Executive summary

### 27 November 2026 Phase 2 native update

The target was revalidated as `WinUAE` at `127.0.0.1` before disposable
writes (AmigaOS 3.2, 68030, Workbench 47.5, Kickstart 47.111). Current-session
`amiga_status`, file transfer and bounded native-program actions succeeded.
No physical-A600 or fleet-wide command was used.

The isolated RAM external-link tests verified active-only APPLY without archive
change, SAVE with active and persistent semantic verification, absence of the
historical staged active Rename DOS 203, and the truthful P222 split between
committed persistent state and unchanged active state. GDB memory/checkpoint
features remain unreliable from the earlier record and were not used.
Recursive external-link-root cleanup remained prohibited; disposable protected
held-original paths were retained rather than traversed.

The current Amigent status call identified the configured target as `WinUAE`
at `127.0.0.1`, with AmigaOS 3.2, Kickstart 47.111, Workbench 47.5, and a
68030. It reported 2,080,768 bytes of chip RAM, 268,435,456 bytes of fast RAM,
`screen_paused: 0`, and `poke: 0`. No fleet-wide operation or contact with the
physical A600 occurred.

The 26 November 2026 current-0.8.0 run is recorded separately in
[NATIVE_INI_REGRESSION_REPORT.md](NATIVE_INI_REGRESSION_REPORT.md). It
positively identified the same WinUAE target, completed 44/44 extended native
cases, exported and host-validated all 124 archived definitions, verified all
supported insertion positions and leaf replacement/deletion, and completed
official-editor Open/Save As/reopen checks. Exact-80 compatibility content
round-tripped byte-for-byte; unsafe 128-character content was not opened in
the editor and was correctly warned/refused/repaired by native commands.
Native parent replacement and broader custom-handler alias matrices remain
outside that completed scope.

The 0.6.0 replacement retest did not reach the guest: `amiga_status` was
refused, bounded rediscovery still identified WinUAE at `127.0.0.1`, and one
reconnect also failed. REPLACE native, GUI and resource results remain
explicitly unverified for 0.6.0; the host suite and 68000 build are complete.

The production 68000 executable was then exercised on copies in
`RAM:DefIconsDeleteTest20261120A/`. A 50-command DELETE sequence covered
successful leaf removal, parent and missing-type refusals, and ten
IMPORT/DELETE round trips. The official editor was also used to inspect the
original, merged, deleted, reimported, and corrected databases. Details and
limitations are recorded below.

The follow-up retest verified detailed `DefIcons` stack inspection, named
system-state capture/comparison, job execution and completed-job output,
screenshot capture and screen comparison, and WinUAE GDB status, register,
and memory reads. A poll during a running job reported that it was still
running but had no output yet; output was available after completion, so
streaming text before completion remains uncertain. The screen comparison
reported 8.595% changed pixels, primarily because the captured screen was the
actively updating Amigent Monitor.

The whole-machine checkpoint save did not succeed: `amiga_emulator(action=save)`
returned “the GDB server did not take the packet.” A subsequent status showed
`stopped (E16)`. Explicit `resume` returned `running`, a final status also
reported `running`, and the unique host checkpoint path remained absent. A
resume request after an earlier GDB memory read also returned a packet error,
but the following status showed the emulator running. Thus the CPU was
verified running after debugger/checkpoint operations, but checkpoint creation
is still unsupported/unverified in this session.

The earlier transport-closed errors and tool-catalog change were real results
from the first attempt; tools reappeared for this follow-up. `amiga_job` used
Amigent-managed temporary command/output files under `RAM:`. No installed
preferences, assignments, icons, recognition rules, startup files, or guest
memory were modified. The user's prior manual GDB checks remain user-reported;
the follow-up GDB calls are separately recorded below as actual MCP results.

## Resilient positioned-import policy

Use normal Amigent file transfer, `amiga_exec`, bounded jobs, task inspection,
screen text, screenshots and normal GUI interaction as the primary test
mechanisms. Do not routinely invoke GDB memory reads or checkpoint creation:
both have produced unreliable or state-changing results and are unrelated to
the structural import tests.

Use a unique, disk-backed workspace under `DH0:` or a verified equivalent such
as `Work:`. Store the executable, fixtures, scripts, logs and outputs there.
Do not use `RAM:` for the persistent source of evidence. Keep an individual
result marker after each successful or rejected operation so reconnecting does
not require rerunning the suite.

After a communication failure:

1. Check the current screen/window, output directory, marker, or other
   command-owned evidence before repeating an operation.
2. Confirm whether the daemon is available with one bounded status check.
3. Resume from the last independently confirmed result.
4. Limit identical retries. Repeated transport refusal is an infrastructure
   failure, not evidence that DefIconsCLI crashed.
5. Prefer a completed-command log, exported database, screenshot, or parser
   comparison over advanced debugger features.
6. Do not change emulator configuration or modify assignments or startup files
   merely to restore an Amigent transport.
7. If Amigent fails to respond after several bounded attempts for the emulated
   WinUAE target, the agent may recover it without waiting for human
   confirmation: first verify the target identity as `WinUAE` at
   `127.0.0.1`, then run `scripts\RestartWINUAE.ps1`. Wait for
   `amiga_wait_up`, then verify the machine again with `amiga_status` before
   continuing. Never apply this automatic recovery to the physical A600 or
   another machine.

### Mandatory automatic crash detection

Every automated native test must flush progress markers sufficiently often to
identify its last successful operation. Establish the normal duration of the
test before increasing iteration counts. A long-running command is not assumed
to be healthy merely because the Amigent request remains pending.

When progress stops unexpectedly or a bounded operation exceeds its measured
duration:

1. capture an Amiga screenshot;
2. inspect it for Software Failure, Guru Meditation, illegal-instruction,
   Suspend/Reboot, disk/volume and other modal requesters;
3. check whether the progress log still advances;
4. inspect the relevant task, wait state and stack;
5. preserve the last completed and current expected operation;
6. collect job output and debugger/task evidence without changing state.

If a screenshot tool fails, record the failure and do not claim that the
screen was visually inspected. Use screen text only as complementary evidence
because it cannot represent picture-drawn requesters or buttons.

On a detected crash, stop starting further tests. Preserve screenshots, logs,
the requester and task state. Do not dismiss or Suspend it. If Amigent remains
responsive for the confirmed WinUAE target, preserve evidence before recovery.
If Amigent itself is unavailable after several bounded attempts, the automatic
WinUAE recovery procedure above may reboot the emulated machine without waiting
for human confirmation. A physical Amiga is never rebooted by this procedure.
If Amigent is unavailable and the target is not the confirmed WinUAE emulator,
use an independent host-side screenshot/debug mechanism only if it is safely
available; otherwise document that the crash state could not be inspected.

Classify and document Amigent incidents separately from functional failures in
[AMIGENT_RELIABILITY_LOG.md](AMIGENT_RELIABILITY_LOG.md). Record the tool,
operation, symptoms, recovery attempt and outcome.

## Current verification matrix

| Requested capability | Result from actual tool calls | Limits / evidence |
|---|---|---|
| 1. Normal AmigaDOS command execution | **Verified** | `Version LIBS:icon.library` returned `rc=0` and `icon.library 47.5`. |
| 2. Loaded libraries, devices and resources | **Verified** | `amiga_loaded(kind=all)` returned loaded objects, versions, bases, and open counts. Two resource entries show anomalously large open values (`16384`); do not treat those as reliable leak counters without clarification. |
| 3. Task enumeration and stack inspection | **Verified** | `amiga_tasks` listed tasks and stack usage; `amiga_task(task=DefIcons, stack=8)` returned its wait state and six available named return addresses (up to eight requested). |
| 4. Memory inspection and disassembly | **Verified** | `exec.library/Forbid` returned 68k disassembly; `dos.library/Write` returned a read-only hex dump. |
| 5. System-state capture and comparison | **Verified; leak result inconclusive** | Before/after snapshots bracketed the 50-command DELETE sequence. Task count stayed 38 and `icon.library` stayed at open count 9. Fast RAM was `-60.8 KB` after the run and `-44.3 KB` after deleting the test script/output; retained Amigent job logs and system activity confound attribution. |
| 6. Job execution and live job output | **Partially verified** | Background `Version` and `List Workbench:` jobs returned `rc=0` and output. A semicolon-combined `Echo; Wait; Echo` job returned `rc=0` but no output. Polling job 5 while running reported “still running” with no bytes; output appeared at completion. Live in-progress text streaming is not confirmed. |
| 7. WinUAE GDB capabilities | **Partially verified** | Emulator status and register reads succeeded. Memory requests at two addresses returned the same status-JSON structure (with changing frame/cycle values), so GDB memory contents are not trustworthy yet. A resume request returned a GDB packet error, but status showed the emulator running. |
| 8. CPU-register inspection through emulator interface | **Verified** | `amiga_emulator(action=registers)` returned D0-D7, A0-A7, PC and SR. Explicit resume returned `running`, followed by status `running`. |
| 9. Screen capture and comparison | **Verified** | Screenshot captured 640x480; saved and compared screen baseline. Diff reported 8.595% change, primarily the active Amigent Monitor log and indicators, not a controlled Workbench UI change. |
| 10. Emulator checkpoint creation | **Failed / not created** | Save returned “the GDB server did not take the packet”; status then showed `stopped (E16)`. Explicit resume and final status both confirmed `running`; the unique checkpoint file was absent. |
| 11. Production offline DELETE / IMPORT | **Verified on WinUAE** | 30 direct leaf deletes and 10 import/delete rounds passed verification; 5 parent and 5 missing-type deletions were refused. Source hashes were unchanged. |

### GDB memory-read caveat

The emulator memory action was requested at both `0x00F815B0` (the PC reported
by the register read) and `0x400008D4` (the ExecBase address reported by
`amiga_status`). Both outputs decoded as the same status-JSON structure
beginning `{"execution":"running","debugger_stopped":false,...}`; the frame
and cycle fields changed between calls. This was not distinct guest memory.
The memory action returned a response, but this content does not validate
address-based memory reads. Treat WinUAE GDB memory inspection as unverified
until a known memory value is read correctly.

The initial catalog change caused the first round of rejected calls; the
follow-up calls above were made after the tools reappeared. The failed
checkpoint save created no file. Amigent's job runner used its own temporary
files under `RAM:`; the named state and screen baselines were saved on the
Windows host. The initial capability survey did not run DefIconsCLI; the
subsequent production regression run is recorded below.

## Evidence categories

- **Verified here:** directly returned by a tool call in this session.
- **User-reported manual verification:** stated in the task but not repeated
  through this session's tools.
- **Release-note capability:** described by the Amigent 1.4.0 release notes,
  but not exercised here.
- **Listed, not verified:** the action appeared in the initial Amigent tool
  catalog, but no successful action result was returned.
- **Not tested:** no successful call completed, including because the MCP
  transport closed and the tool catalog changed.

## Production DELETE and editor verification

The target remained the WinUAE profile at `127.0.0.1` (AmigaOS 3.2,
Kickstart 47.111, Workbench 47.5, 68030). The production executable and
fixture copies were in `RAM:DefIconsDeleteTest20261120A/`; no operation wrote
to installed preferences, ENV/ENVARC assignments, icon files, or startup
files.

The final LF-terminated AmigaDOS test job completed with return code 0 and
performed 50 DELETE invocations:

- 30 ordinary leaf deletions succeeded.
- Five attempts to delete parent `sound` and five attempts to delete missing
  type `not-a-type` were refused without output. Direct reruns of each
  refusal returned 10.
- Ten IMPORT operations each produced a 125-type database, followed by a
  successful DELETE. Across all 40 successful deletions, the production
  output reported both hierarchy validation and output verification passed.
- Generated loop outputs were removed immediately after each successful
  round. The stress script and the standalone post-stress output were also
  removed after verification; Amigent job history was retained.

The merged input stayed 2,776 bytes with SHA-256
`18c37e02d0a0523259c5bed2edb8a329fe02e687843f6ea3bb2b9ca1a94b3359`.
The original and no-FLAC databases stayed 2,752 bytes with SHA-256
`3ce79c999844ec6de265c97e050399753a82a2deb70d142e1c12b07e7d8fddba`.
Standalone warmup and post-stress deletion outputs matched the original
database byte-for-byte.

The official DefIcons preferences editor was opened from its known
`DH0:Prefs/DefIcons` location. Its Project/Open requester loaded the original,
merged, deleted, reimported, and corrected databases. FLAC was absent in the
original and deleted cases, present below `sound` in the merged and reimported
cases, and the corrected rule showed `Contains "fLaC" At Offset: 10`. No Save
or Use action was selected. Save As was canceled because the filename field
contained unintended text and safe replacement could not be verified; the
Save As round trip remains untested. Project/Quit closed the editor without a
save prompt or error. WinUAE stayed running, no Software Failure requester
appeared, and Amigent reported no guru alert. Physical ENV/ENVARC assignment
aliases were not tested during this WinUAE run.

The resource result is deliberately inconclusive. The pre-test snapshot
reported 38 tasks, 2,009 KB chip RAM, and 252,538 KB fast RAM. After the
sequence it reported 38 tasks and 252,477 KB fast RAM. Deleting the script
and generated output recovered 16.5 KB, leaving a 44.3 KB fast-RAM difference
from baseline. `icon.library` remained at open count 9. Amigent retained job
outputs of 2,671, 11,533, and 26,711 bytes; therefore this system-wide memory
delta cannot establish a CLI leak or prove its absence.

## Environment

| Item | Value | Evidence |
|---|---|---|
| Amigent Windows package | 1.4.0 | User-reported setup |
| Amiga daemon/protocol | 1.4.0 / protocol 6 | User-reported setup |
| Emulator profile | WinUAE | User-reported setup; current `amiga_status` identified `WinUAE` |
| Amigent endpoint | `127.0.0.1:6801` | User-reported setup; `amiga_status` returned address `127.0.0.1` |
| WinUAE GDB endpoint | `127.0.0.1:2345` | User-reported setup and manual verification |
| CPU / Kickstart | 68030 / 47.111 | Current `amiga_status` |
| RAM | 2 MB chip-class / 256 MB fast | Current `amiga_status` (`chip_total` 2,080,768; `fast_total` 268,435,456 bytes) |
| MMU | Disabled | User-reported setup; not returned by `amiga_status` |
| TLS/key authentication | Not required for local emulator | User-reported setup |
| Saved WinUAE configuration | Registered in `amigas.json` | User-reported setup |
| Physical A600 | Registered separately; available only under explicit scoped authorisation | Verify returned name and address before every authorised hardware session |

The initial tool catalog exposed the tools summarized below. Tool listing alone
does not verify an action; use the current verification matrix above for
successful calls and limitations.

`amiga_status` was verified. Other release-note tools relevant to failure
analysis include `amiga_gurus`, `amiga_where`, `amiga_debug_log`,
`amiga_trace`, `amiga_locks`, and `amiga_cpu`; these were not exercised in
this retest. Do not use `amiga_memory_write` for this project.

## Release-note tool review

- `amiga_loaded` is useful for actual loaded libraries, devices, resources,
  resident modules, and running-program hunks; it reports versions and open
  counts rather than merely listing files on disk.
- `amiga_tasks` reports task state and stack usage; `amiga_task` adds focused
  wait/stack inspection. The release notes also describe priority changes and
  Ctrl-C, which are state-changing and outside this read-only test plan.
- `amiga_memory` reads RAM and Kickstart ROM as hex, text, or 68k disassembly.
  Release notes explicitly exclude custom chips and boards. Its named library
  calls can help interpret code around relevant library calls.
- `amiga_state` is directly useful for before/after leak checks: it saves a
  baseline, runs and quits a program, then compares memory, open libraries,
  tasks, and ports.
- `amiga_job`, `amiga_jobs`, and `amiga_job_output` support concurrent jobs,
  final return codes, and output while a job is still running. `amiga_break`
  stops a job; avoid it unless a bounded test is genuinely stuck.
- `amiga_emulator` adds WinUAE GDB access for registers and memory, including
  when the guest hangs, and can save the whole machine. Its debugger operations
  may pause execution, so CPU resume/verification is a required cleanup step.
- `amiga_screen_diff` compares the current screen with a saved image and
  reports changed area/boxes. This is most useful for controlled Workbench
  checks with a stable baseline, not for unbounded desktop screenshots.

Release-note actions `amiga_gurus`, `amiga_where`, `amiga_debug_log`,
`amiga_trace`, `amiga_locks`, and `amiga_cpu` may help crash and hang
investigation, but were not exercised in this retest. `amiga_memory_write`
is not permitted for this project.

The release notes report `amiga_trace` testing on 68000 and 68040 systems; they
do not establish tracepoint behavior on this configured 68030. Confirm support
with the active tool and a safe disposable target before relying on it.

The initial status returned `screen_paused: 0`. After the register read,
`resume` returned `running` and status confirmed it. After memory reads, a
resume request returned a packet error but status still showed `running`.
Checkpoint save returned a packet error and status showed `stopped (E16)`;
explicit resume returned `running`, and final status confirmed `running`.
Always verify status after debugger operations, including when `resume`
returns an error.

### Tool availability and probe record

The first attempt's transport/catalog errors were followed by a tool reload.
The follow-up successfully called `amiga_task`, `amiga_state` save/compare,
`amiga_job`, `amiga_jobs`, `amiga_job_output`, `amiga_screenshot`,
`amiga_screen_diff`, and `amiga_emulator` status/register/memory/resume/save.
The checkpoint save was rejected by the GDB server and created no file.
`amiga_job_output` could be polled while a job was running, but returned no
bytes until the command completed; completed output was retrieved correctly.
No fleet command was run.

## Relationship to existing DefIconsCLI regression coverage

The current host regression suite and hardware records already cover:

- parser, resolver, hierarchy, serializer and JSON round trips;
- compatibility boundaries and all tested recognition-byte escaping paths;
- JSON import/merge success and error paths, destination preservation, and
  invalid-input rejection;
- clone planning/copy outcomes and icon mutation semantics;
- disposable-root Amiga integration, icon.library DiskObject loading,
  metadata preservation, source immutability, replacement/backups, and
  failure handling.

The detailed compatibility baseline is in
[`DEFICONS_OS32_COMPATIBILITY_REGRESSION_TESTS.md`](DEFICONS_OS32_COMPATIBILITY_REGRESSION_TESTS.md).
Existing environment and editor crash history is in
[`DEFICONS_OS32_EDITOR_CRASH_INVESTIGATION.md`](DEFICONS_OS32_EDITOR_CRASH_INVESTIGATION.md).
Those historical results remain distinct from the current status, successful
read-only MCP calls, user-reported manual GDB checks, and MCP actions not
verified here.

The relevant existing tests are `tests/test_icon_resolver.c` for icon
resolution and metadata, `tests/test_icon_clone.c` and
`tests/test_icon_mutation.c` for operation planning and failure cases, and
`tests/test_icon_clone_amiga.c` for the disposable DOS/icon.library backend.
`tests/test_json_import.c` and `tests/test_merge.c` cover malformed-input and
rejected-output behavior that can be paired with bounded Amiga-side command
tests. Use the existing tests as the expected-result oracle; emulator
observability should add evidence, not replace these assertions.

## Recommended use of Amigent 1.4 for future tests

### Memory/resource leak checks

1. Use a disposable emulator session and take a baseline state capture before
   the operation. Record relevant memory totals and loaded-object open counts.
2. Run a small focused DefIconsCLI operation, let it exit, and compare the
   post-run system state. Repeat the same operation in fresh or controlled
   conditions to distinguish persistent deltas from normal cache/Workbench
   activity.
3. For commands that open `icon.library`, compare its open count before and
   after process exit. Also compare tasks, ports, and memory allocations. Do
   not interpret a single system-wide free-memory delta as a leak without
   controlling for screen/cache activity.
4. Prefer `LIST ICONS`, `INFO`, or existing read-only paths first. Exercise
   CLONEICON/SETICON/SETTOOL only with the existing isolated disposable-root
   harness and its established preflight checks.

### Error-path tests and live job output

- Use a uniquely named job for each test, capture output while it runs, then
  collect its final return code/output. This can improve on logs that only
  capture a command after completion and can make hangs or partial output
  visible.
- Prioritize missing input, malformed data, unsupported opcode, compatibility
  rejection, inaccessible disposable paths, and allocation/error branches
  already represented by host tests.
- Keep each job bounded and operate only on fixture copies in a disposable
  `RAM:` directory. Do not write to installed `ENV:`/`ENVARC:` icons,
  recognition databases, or startup files.

### Crash and hang investigation

- Before and immediately after a failure, capture Amigent status, guru history,
  recent execution history, task state/stack, and relevant debug-log addresses.
- Use `amiga_where` to map a reported address and read/disassemble only
  relevant RAM or ROM ranges. Preserve the original crash evidence before
  restarting the emulated machine.
- For hangs, task wait/stack information and screen/window lock ownership can
  help distinguish deadlock, blocked I/O, and CPU-bound behavior.
- Do not use memory patching. Current `amiga_status` reported `poke: 0`, and
  this project does not need `amiga_memory_write` for the proposed tests.

### icon.library and Workbench integration

- Record `icon.library` version/open count before and after each relevant
  command. Check reference-count balance after success and every exercised
  failure path, while accounting for Workbench's own background activity.
- Use screen captures/diffs for read-only Workbench state checks, such as
  confirming a disposable test view or requester. Keep screen expectations
  narrowly scoped to avoid false positives from clocks, pointer movement, or
  unrelated desktop changes.
- Keep any icon files, output databases, and test fixtures under a unique
  disposable root. Installed recognition databases may be edited only by an
  explicitly authorised, documented acceptance plan with verified active and
  persistent backups and a restoration procedure. Never expand the test into
  unrelated installed icons or startup-file changes.

### Debugger, GDB, and checkpoint workflow

- Before pausing WinUAE, note the current running state. Read capabilities,
  registers, and only the memory needed for the investigation.
- Resume the CPU in a guaranteed cleanup step after every debugger action,
  including failures, then verify the emulator is running. The user's manual
  register verification is not a substitute for this per-test cleanup.
- A checkpoint saves the whole machine according to the release notes. Before
  using it, confirm the tool's output-path and disk/state semantics and choose
  an explicitly disposable host-side destination. Do not restore or overwrite
  a checkpoint unless separately authorized. Checkpoint safety and availability
  remain unverified in this report.

## Recommended staged workflow

1. Select the machine authorised for the test and verify its returned name
   and address. WinUAE is the default. Access the physical A600 only under
   explicit scoped authorisation. Never run an unauthorised fleet-wide
   operation.
2. Verify tool availability in the active session, then begin with bounded
   identity/status and screen probes. A working screen channel does not imply
   the separate command/control endpoint is available.
3. Save a reproducible baseline and run one bounded test/job at a time using
   fixture copies under a verified disk-backed `DH0:` or equivalent directory.
4. Capture output, return codes, state deltas, and any relevant screen diff.
   If a debugger is used, always resume and verify the CPU before cleanup.
5. Run the existing host suite for code-level regressions; use emulator
   results only for behavior that requires AmigaOS, icon.library, or Workbench.
6. Preserve execution history and diagnostic evidence. Do not “clean up” by
   deleting paths unless they were created by that test and their exact paths
   have been verified.
7. Before any authorised installed-database acceptance operation, create,
   transfer and independently verify separate active and persistent backups.
   Stop if both originals cannot be restored.
8. When the command/control endpoint is unavailable but Intuition input still
   works, use Workbench's Execute Command requester only for an already-known
   safe command and record that evidence separately. Use direct GUI file
   requesters for editor verification; do not modify installed preferences
   outside the authorised test plan.

## 23 November 2026: Amigent 1.5.0 REPLACE validation

The refreshed local target was registered as `WinUAE` at `127.0.0.1`; no
request was sent to the physical A600 or the separate Amiga registration.
`amiga_status` identified AmigaOS 3.2, Kickstart 47.111, Workbench 47.5, 68040
with FPU, 2,080,768 bytes of chip RAM and 268,435,456 bytes of fast RAM.
`Version Workbench:Programs/Amigent/amigentd` returned `amigentd 1.5.0`.
The 1.5.0 status interface did not expose a numeric protocol, so the previous
protocol-6 description remains historical and was not asserted for this run.

The clean 68000 production build and complete host suite passed. The executable
remained 109,020 bytes with SHA-256
`076E849F934F33759D7F3368EA70A184E12BDA230F2C81AC9AA0C4E91ECF3107`.
All guest files were copied into the fresh disk-backed
`Work:DefIconsCLI-Replace-20261123-1408` directory.

The following matrix combines host and native evidence:

| Test | Host | Native rc | Byte comparison | Editor verification |
|---|---|---:|---|---|
| FLAC baseline insertion | PASS | 0 | PASS | PASS: opened, FLAC after `wav` under `sound` |
| FLAC identical replacement | PASS | 0 | PASS | PASS |
| FLAC corrected replacement | PASS | 0 | PASS | PASS: `Contains "fLaC"` and offset 10 |
| FLAC restoration | PASS | 0 | PASS | PASS: original offset 0 |
| Parent replacement (8 to 7 bytes) | PASS | 0 | PASS | PASS: opened, 11 children retained, empty rule list |
| Parent restoration | PASS | 0 | PASS | Native CLI/export verified; open not repeated |
| Root replacement (9 to 10 bytes) | PASS | 0 | PASS | File/hierarchy opened; implicit root rule is not selectable |
| Root restoration | PASS | 0 | PASS | Native CLI/export verified; open not repeated |
| Equal-length corrected record | PASS | 0 | PASS | PASS |
| Shorter record | PASS | 0 | PASS | PASS |
| Longer record | PASS | 0 | PASS | PASS |
| Failure paths | PASS | 10 each | No output | N/A |

For every successful replacement, the production output reported 125 types,
124 unrelated records preserved, and passing hierarchy, position and output
verification. Parent operations reported 11 immediate descendants; root
operations reported 14 immediate children and 124 descendants. The unchanged
source was downloaded after all tests and still had hash
`18c37e02d0a0523259c5bed2edb8a329fe02e687843f6ea3bb2b9ca1a94b3359`.

Native exports for corrected, parent-shorter, root-longer, longer-FLAC and
restored outputs were downloaded and were byte-identical to the corresponding
host exports. The corrected FLAC export was 108,733 bytes; the parent-shorter,
root-longer and longer-FLAC exports were 108,602, 108,863 and 108,859 bytes.
The restored export was 108,732 bytes with SHA-256
`31242449fa84b503be161248e6385d7fb2d9fbefb68b61cba1a664ede62aa960`.

Eight native failure paths returned 10: nonexistent target, mismatched parent,
malformed JSON, conflicting positioning, existing output, source/output
alias, duplicate REPLACE and value-bearing REPLACE. Output-directory listing
showed no rejected file. Installed preferences and icons were not selected as
inputs or outputs.

Direct `amiga_screenshot` and `amiga_ui_tree(pictures=True)` calls failed in
the 1.5.0 MCP interface with an image-serialization error. `amiga_screen_diff`
successfully captured the corrected and restored editor states under
`test-output\replace-validation-20261123\native`. The corrected capture visibly
shows `Contains "fLaC"` and `At Offset: 10`. The editor was closed with
Project/Quit.

The 23 November completion pass used Amigent 1.5.0 at the verified `WinUAE`
entry and completed the remaining safe Save As path. The corrected generated
database was saved as `gui-saveas-20261123.prefs` in the existing disposable
output drawer, quit and reopened without error. FLAC remained in the expected
position and the rule retained offset 10. The downloaded 2,776-byte file and
its full JSON export were byte-identical to the corrected input; the SHA-256
was `6563255fb822ef51ab62b8d4bca437d5750e2c015a4abb138f2a5577a99001f6`.

The Advanced Settings button overlapped the lower filetype-list rows with
both the original database and a generated database at the current 640x480
Workbench resolution. The editor has no window-size gadget, so resizing was
not available. Because the layout is unchanged by database content, this is
recorded as an external AmigaOS 3.2 editor layout issue. Screenshots remain
under `test-output\replace-validation-20261123`.

The reproducible hash, input-fixture and return-code records are retained in
`test-output\replace-validation-20261123\native-manifest.csv` and
`native-failures.csv`. No native command, byte, hierarchy, parser or editor
open failed. The only strict editor-display limitation is inherent to the
fixture/UI: `project` is the sole implicit root and is not a selectable entry
in the editor list, so its modified rule cannot be visually selected.

## 23 November 2026: Priority 4 icon-format validation

The current `amiga_machines` inventory returned `WinUAE` as the default saved
entry at `127.0.0.1`, online, with A600 offline and a separate `Amiga` entry.
An initial request for the user-described name `WinUAE amigent` was rejected
as nonexistent. No command was sent to A600 or `Amiga`. `amiga_status` for the
verified `WinUAE` entry identified AmigaOS 3.2, Kickstart 47.111, Workbench
47.5, 68040 with FPU, 2 MB chip RAM and 256 MB fast RAM, with the emulator
still running afterward.

All guest work used the fresh disk-backed
`Work:DefIconsCLI-Priority4-20261123` directory. The 68000 native harness,
LF AmigaDOS script and three copied icon fixtures were uploaded there. The
first script upload retained Windows line endings and AmigaDOS rejected its
`FAILAT` line as `bad number`; the retained script was converted to LF and the
batch then returned 0. This was a script transport/line-ending failure, not
an icon or DefIconsCLI failure.

Representative native cases passed for classic planar
`OS1.3/Prefs.info`, NewIcons `Newicons/Apps.info`, and GlowIcon/ColorIcon
`ColorIcons/AmigaMail.info`. Each result loaded with `icon.library` 47 and
passed SETTOOL, SETICON refusal/replacement/USESOURCE/SAVE, CLONEICON
byte equality, source immutability, metadata, planar-image and extended-data
checks. The GlowIcon assertions compare the raw bounded `FORM/ICON` payload
after each mutation. NewIcons artwork is retained as exact IM1/IM2 ToolTypes.

The guest log and generated clone/SETICON icons were downloaded. Windows
comparison showed all three CLONEICON outputs byte-identical to source,
NewIcons `IM1`/`IM2` ToolType artwork byte-identical after SETICON, and
GlowIcon `FORM/ICON` tails byte-identical after SETICON. This run did not
modify installed ENV/ENVARC icons, assignments, preferences, startup files or
memory.

Available actions actually used were `amiga_machines`, `amiga_status`,
`amiga_mkdir`, `amiga_put`, `amiga_exec`, `amiga_read_text` and
`amiga_get`. No debugger or checkpoint action was used; WinUAE was verified
running after the batch.

## Conclusion

The 1.4.0 and 1.5.0 sessions collectively verified the WinUAE identity, core
Amigent capabilities, bounded DELETE/IMPORT behavior and the native 0.6.0
REPLACE byte/resizing matrix. The 2026-11-23 run did not encounter a transport
failure. Historical job polling, GDB memory and checkpoint limitations remain
recorded above rather than being reclassified as DefIconsCLI failures. No
production DefIconsCLI source changed during this validation. The 0.6.0
REPLACE milestone is complete for practical use. The official editor does not
expose the implicit root rule for visual selection, but root file opening,
hierarchy, native JSON and exact host/native byte evidence all passed. A later
completion-time reconnect was refused before `amiga_status` returned, so no
additional guest operation was attempted and the saved native evidence was
revalidated locally instead. The final Save As/reopen/download pass is also
complete and byte-lossless; the only observed editor issue is its independent
Advanced Settings layout overlap. The subsequent Priority 4 batch also
completed icon-format compatibility with representative classic, NewIcons and
GlowIcon fixtures, so the practical Priority 4 objective is complete.
