# DefIconsCLI A600 findings investigation

Date: 27 November 2026

## 1. Executive summary

This was an investigation only. No production source was changed, no
recognition definition was edited, and no change was committed or pushed.

The A600's most important observation is reproducible as a **reporting and
transaction-model risk**, but DOS error 203 itself was not reproduced on the
available WinUAE target. WinUAE and the A600 both use an AmigaOS 3.2 external
hardlink arrangement, although WinUAE did not provide a safely isolated
cross-volume RAM-to-disk test target equivalent to the installed
`RAM:ENV`/`ENVARC:` relationship.

The production implementation writes `ENVARC:` first and then `ENV:`. A
persistent write can therefore make the desired icon visible through `ENV:`
before the second install starts. The second install currently treats that
active view as an ordinary file transaction. Any failure in that second
transaction is reported as partial failure and return code 10, even when the
requested result is already visible in both scopes.

A related condition was **confirmed** on WinUAE with DOS error 222: the new
icon had been committed, but deletion of the held protected original failed.
The low-level install returned failure although the requested Default Tool
was present at the destination. This proves that “install failed” is not
necessarily equivalent to “requested content is absent”.

Two additional conclusions are firm:

- Empty Default Tool input is blocked by the SETTOOL validation contract, not
  by `icon.library`. The internal writer successfully created disposable icons
  with `do_DefaultTool == NULL`.
- The Targa, TIFF and SMUS observations are explained by the installed
  recognition database and its native matching behavior. `DefIconsCLI TEST`
  delegates identification to the active global hook; it does not interpret
  those rules itself.

## 2. Test environment and configuration

### WinUAE identity

Amigent returned the expected target:

- Name/address: `WinUAE` / `127.0.0.1`
- AmigaOS: 3.2
- Kickstart: 47.111
- Workbench: 47.5
- CPU/FPU: 68030 / 68882
- RAM: 2,080,768 bytes Chip, 268,435,456 bytes Fast
- `icon.library`: 47.5
- RAM handler: 47.57
- Amigent/guest instance was running at final status check

The separately registered physical A600 was never contacted and no fleet-wide
command was used.

### ENV layout

Read-only AmigaDOS inspection established:

```text
ENV:    RAM Disk:ENV
ENVARC: Workbench:Prefs/Env-Archive
```

The startup script contains:

```amigados
MakeLink RAM:ENV to ENVARC: FORCE
```

At baseline, `ENV:Sys` contained six materialized entries while `ENVARC:Sys`
contained 47. This is consistent with the requested copy-on-demand external
hardlink arrangement, not a complete traditional boot-time copy.

All executable tests used new `RAM:` paths. A temporary `RAM:` linked pair
was also tested to establish linked-view behavior. That pair was on the RAM
handler and does not fully simulate `RAM:` linking to disk-backed
`Workbench:Prefs/Env-Archive`.

### Build

The source version is 0.8.0:

- `src/deficons_version.h`: `DEFICONS_CLI_VERSION "0.8.0"`
- `src/main.c`: version tag `DefIconsCLI 0.8 (24.11.2026)`
- 68000 production binary: `build/DefIconsCLI`, 140,600 bytes

The build was already current and `make build/DefIconsCLI CPU=68000`
completed successfully.

## 3. Source revision investigated

```text
ebdf8f98f1d66a50c80ce8b654de886d95185901
update to output text
```

Initial Git status contained only the supplied untracked A600 report:

```text
?? test-output/A600-DefIcons-and-picture-datatypes.md
```

## 4. Summary of original A600 findings

The supplied A600 report recorded:

- all SETTOOL SAVE/REPLACE operations for six music and five video
  associations returning code 10/DOS 203 on the active update;
- requested Default Tools being present and verified in both `ENV:Sys` and
  `ENVARC:Sys`;
- an empty Default Tool being rejected, requiring SETICON/USESOURCE from a
  prepared icon;
- 80x64 Targa recognized, but 16x16 Targa falling back to `project`;
- big-endian TIFF recognized, but little-endian TIFF falling back;
- standard IFF SMUS missing the dedicated association in at least one file;
- CHECK warning on unset project icons and `System:Prefs/Pointer`, while
  `SYS:Prefs/Pointer` existed;
- icon graphics and ToolTypes surviving the tested mutations.

## 5. Reproduction results

### SAVE / REPLACE matrix

| Case | Result | Reproduction |
|---|---|---|
| Neither destination exists, independent roots | Persistent and active installs both succeeded, DOS 0, requested tool present | CONFIRMED |
| Only archive exists initially in linked view | Creating archive immediately made linked active path visible with the new tool; a second active install still succeeded on RAM-to-RAM link | PARTIALLY REPRODUCED |
| Both destinations exist, independent roots | Replacements succeeded and retained valid backups | CONFIRMED |
| Different Default Tool on repeated replace | Old value changed to new value in both scopes | CONFIRMED |
| Same Default Tool repeatedly | Covered by logic and harness setup but not independently repeated in this run | NOT TESTABLE |
| SAVE without REPLACE | Planner refuses; native and host tests preserve existing file | CONFIRMED |
| Session-only APPLY | Native disposable harness created only active icon and preserved source | CONFIRMED |
| Protected destination | New content committed, cleanup of protected held original failed; returned DOS 222 rather than success | CONFIRMED |
| Missing/invalid destination directory | Host fault injection covers refusal; native cross-scope matrix not completed | PARTIALLY REPRODUCED |
| Actual cross-handler `RAM:ENV` to disk-backed `ENVARC:` update | Not safe to perform without changing the protected installed environment | NOT TESTABLE |
| A600 DOS error 203 | Not reproduced on independent roots or the RAM-to-RAM external link | NOT REPRODUCED |

Detailed command evidence is retained under
`test-output/DefIconsCLI-A600-investigation-20261127/`.

### Recognition matrix

All samples below were passed directly to `DefIconsCLI TEST` and the active
global identify hook.

| Fixture | Header evidence | Identified type |
|---|---|---|
| 80x64 Targa | width/height `50 00 40 00` at offset 12 | `targa` |
| 16x16 Targa | width/height `10 00 10 00` at offset 12 | `project` |
| little-endian TIFF | `49 49 2A 00` | `project` |
| big-endian TIFF | `4D 4D 00 2A` | `tiff` |
| FORM SMUS with `SMUS` at offset 8 | `46 4F 52 4D 00 00 00 08 53 4D 55 53` | `iff` |

These results confirm the A600's classification pattern without invoking a
different parser or editing the database.

## 6. Detailed root-cause analysis

### 6.1 Scope ordering exposes a dynamic external-link view

`src/icon_mutation.c` executes SAVE in this order:

```c
writes_persistent = request->mode == ICON_MUTATION_SAVE;
if (writes_persistent)
    install_icon(... report->persistent_destination ...);

install_icon(... report->active_destination ...);
```

Relevant locations are `src/icon_mutation.c:651-698`.

The planner classifies active/persistent identity before these writes at
`src/icon_mutation.c:387-470` and `src/icon_mutation.c:640-649`. It does not
reclassify after the persistent write. In a copy-on-demand environment, the
archive operation can change what `ENV:` exposes before the active install
starts.

The WinUAE linked probe confirmed this timing: after the persistent install,
the active path already returned the requested tool before the active
install was called. On the RAM-to-RAM link the second operation succeeded,
so this evidence does **not** establish what operation generated the A600's
203. It does establish why a reported active failure can coexist with the
correct result in both scopes.

### 6.2 A failed second transaction produces return code 10

`icon_mutation_run` maps any active install failure after a persistent
success to `ICON_MUTATION_PARTIAL`:

```c
report->status = writes_persistent
    ? ICON_MUTATION_PARTIAL : status;
report->error_code = report->active_error;
```

`src/main.c:1340-1394` maps any non-success mutation to
`RETURN_ERROR` (AmigaDOS return code 10). `src/commands.c:1087-1115` prints
“Persistent saved and verified” and “Active update failed”.

This mapping is correct only if the active result was not supplied through
the persistent external-link view. The planner does not verify that
distinction.

### 6.3 The 203-generating operation is unresolved

The active transaction can return DOS errors from several places in
`src/icon_clone_amiga.c`:

- initial target inspection: 1040-1092;
- `PutIconTagList`: 1121-1141;
- staged icon verification: 1152-1156;
- backup copy: 1160-1165;
- rename of existing destination: 1167-1171;
- rename of staged replacement: 1175-1179;
- final verification: 1181-1183;
- deletion of held original: 1185-1192;
- cleanup: 1231-1258.

DOS 203 means an object-exists condition. The code does not record the
operation name with the error, so the A600 report cannot distinguish a temp
directory collision, rename conflict or cleanup conflict. A deterministic
cross-handler 203 reproduction and operation-level native instrumentation
are still required. The 203 root cause must not be attributed to a specific
operation without that evidence.

There is a secondary correctness concern at
`src/icon_clone_amiga.c:620-658`: `create_temp_directory` records the failed
`CreateDir` error on a collision and then returns success on a later attempt
without clearing that value. The installer and caller generally use the
operation status, but this is a latent stale-`IoErr` source and should be
fixed in a future patch. Forced nearby collisions did not reproduce 203 on
this WinUAE run.

### 6.4 Cleanup failure after commit is confirmed

The protected-file test produced DOS 222:

```text
PERSISTENT_STATUS=0 DOS=222
PERSISTENT_ICON=OK TOOL=C:List
```

The new destination was already committed and readable. The failure was
deleting the held original at `src/icon_clone_amiga.c:1185-1192`.
`destination_committed` remains true, and no rollback occurs on the cleanup
path. The backup recovery file remains available.

This is a confirmed implementation/diagnostic defect: the outcome is not a
simple failed replacement. A future result model needs at least:

- committed and verified;
- committed with cleanup failure;
- rollback complete;
- rollback failed.

### 6.5 Empty Default Tool is rejected at validation

SETTOOL's request path requires a non-empty `TOOL` value in:

- `src/main.c:681-716`
- `src/icon_mutation.c:128-143`
- `src/icon_mutation.c:369-383`

`valid_tool_path` explicitly rejects `path == NULL` and `path[0] == '\0'`.

The internal Amiga installer supports clearing:

```c
if (default_tool != NULL && default_tool[0] != '\0')
    temporary_tool = (char *)default_tool;
disk_object->do_DefaultTool = temporary_tool;
```

See `src/icon_clone_amiga.c:1118-1134`.

A direct disposable call passed an empty string and successfully wrote both
icons with `Default Tool: <unset>`. The restriction is therefore an interface
decision rather than an icon.library limitation.

There is also a confirmed diagnostic defect. `icon_mutation_run` zeroes the
report and validates the empty tool before assigning `report->kind`, mode,
type and destinations. A real `SETTOOL TYPE=mod TOOL="" DRYRUN` therefore
printed a generic `SETICON`/blank-type failure report. See
`src/icon_mutation.c:359-405`.

### 6.6 Recognition is delegated to the native hook

`src/deficons_test_amiga.c:181-232` requests:

```c
{ ICONGETA_IdentifyBuffer, ... },
{ ICONGETA_IdentifyOnly, TRUE }
```

DefIconsCLI does not parse the recognition operands for TEST. It accepts the
identified type returned by the global hook. The Targa, TIFF and IFF/SMUS
outcomes therefore classify as installed recognition-database limitations,
not DefIconsCLI byte-order, mask or offset defects.

The checked-in editor-rule inventory also contains a distinct SMUS offset-8
record, demonstrating that offset-24 behavior is database/version/path
specific. The current WinUAE database did not recognize the minimal SMUS file
as `smus`; the native hook returned `iff`.

### 6.7 CHECK intentionally uses native path resolution

`src/deficons_check_amiga.c:12-38` calls DOS `Open` on the exact stored path.
It does not rewrite `System:` to `SYS:`.

WinUAE CHECK reported:

```text
System:Prefs/Pointer
DOS error 218 (device (or volume) is not mounted)
```

`Assign` listed `SYS` as `Workbench:` but no `System:` assignment. Therefore
the warning is correct for this installation; the two names are not
interchangeable.

Intentionally unset Default Tools are currently only specially described
when the effective icon type is a project icon. `src/deficons_check.c:301-331`
warns “project icon has no Default Tool”. It cannot distinguish intentional
from accidentally unset. A separate informational category would be safer
than suppressing these warnings.

### 6.8 Read-only INFO can materialize icons

`icon_resolver_probe_amiga` calls `GetDiskObject` for each active candidate
(`src/icon_resolver_amiga.c:373-488`). Under the external hardlink setup that
read can materialize an archive entry in `RAM:ENV`.

Observed before `INFO TYPE=lharc`: six `ENV:Sys` entries. Observed afterwards:
eight, adding `def_lharc.info` and its `archive` ancestor. The later
recognition tests added the `project`, `picture` and `iff` candidates.
These cache entries were removed through their exact resolved `RAM:` paths
after capture; `ENV:Sys` returned to the original six entries.

CHECK resolves persistent scope in `deficons_check_run`; it did not produce
the same active materialization. INFO and active read/plan operations should
document that the OS, not DefIconsCLI, may materialize on demand.

## 7. Source files and functions responsible

| Area | Source/function |
|---|---|
| CLI argument acceptance | `src/main.c:328-347`, `:681-716` |
| Empty tool/path validation | `valid_tool_path`, `src/icon_mutation.c:128-143` |
| SETTOOL source selection and request construction | `icon_mutation_run`, `src/icon_mutation.c:335-699` |
| SAVE ordering | `icon_mutation_run`, `src/icon_mutation.c:651-698` |
| Destination/alias inspection | `classify_paths`, `src/icon_clone_amiga.c:355-432` |
| Temporary directory retry | `create_temp_directory`, `src/icon_clone_amiga.c:620-658` |
| Default Tool and backup transaction | `icon_clone_amiga_install_icon`, `src/icon_clone_amiga.c:1006-1265` |
| Partial-failure report and CLI output | `src/commands.c:979-1135` |
| Mutation return-code mapping | `src/main.c:1336-1404` |
| Native recognition hook | `deficons_test_identify_amiga`, `src/deficons_test_amiga.c:144-232` |
| CHECK path probing | `deficons_check_probe_tool_amiga`, `src/deficons_check_amiga.c:12-38` |
| Active icon materialization | `icon_resolver_probe_amiga`, `src/icon_resolver_amiga.c:330-488` |

## 8. Proposed corrections (not implemented)

1. Re-run active/persistent identity classification after the persistent
   install. If both paths resolve to one object and the requested Default
   Tool is already verified, record the active result as archive-supplied and
   do not perform a redundant replacement.
2. Introduce a committed-with-cleanup-error transaction state. Retain the
   backup path and verify the destination before deciding return code.
3. Capture operation names with every failed AmigaDOS call and return the
   first causative error. Do not report a later cleanup error as the primary
   cause without preserving both.
4. On every successful temporary-name retry, clear the obsolete create
   error. Do not let an earlier successful allocation leave a stale 203.
5. Add an explicit mutually exclusive `CLEAR` SETTOOL mode. Represent it as
   an override-to-null flag, not as an empty path string.
6. Populate mutation report command/type/mode fields before semantic
   validation, so invalid CLEAR or TOOL reports remain correctly labelled.
7. Classify unset project icons separately as `INTENTIONAL/UNSET` versus
   `BROKEN TOOL`, without suppressing current warnings until a user policy is
   defined.
8. Add optional verbose TEST output from the native provider only if that
   provider can expose evaluated rule details. DefIconsCLI cannot truthfully
   synthesize rule-level reasons from a type returned by the hook.

## 9. Recommended automated regression tests

1. Fake a two-phase alias change: ENV and ENVARC are distinct before the
   persistent install, then alias immediately afterwards. Verify that SAVE
   recognises one verified desired state rather than manufacturing an active
   failure.
2. Inject failure at each operation in `icon_clone_amiga_install_icon`,
   independently: stage write, stage verification, backup copy, first rename,
   final rename, final verification, held-original deletion and directory
   cleanup.
3. Inject held-original deletion failure after final verification. Assert
   `COMMITTED_WITH_CLEANUP_ERROR`, correct destination content, recovery path
   and non-destructive CLI advice.
4. Force temp directory name collisions. Assert a successful retry returns
   DOS 0 and a genuinely exhausted retry returns 203.
5. Add SETTOOL `CLEAR` APPLY and SAVE unit tests. Assert `DefaultTool == NULL`
   while type, stack, position, ToolTypes, classic images and extended image
   payloads remain equal.
6. Add CLI tests for empty TOOL, missing TOOL and CLEAR; require an
   operation/type-accurate error report.
7. Add native test fixtures for 16/80 Targa, little/big TIFF and standard
   IFF SMUS through the identify hook; expected results should be
   database-version aware.
8. Add CHECK cases for:
   - `System:` absent but `SYS:` valid;
   - logical assign and alternate volume alias;
   - intentionally unset project tool;
   - bare command-path tool.

## 10. Recommended follow-up real A600 tests

1. Run a diagnostic build that prints operation name, returned boolean and
   immediate `IoErr()` around every active transaction step. Write only to a
   dedicated `RAM:`-to-archive-equivalent test root; do not use installed
   icons.
2. Capture the physical locks and SameLock relation before and after the
   persistent write.
3. Exercise the 12-state matrix from the task with a uniquely named icon in a
   disposable external-hardlink archive pair. Include demand-loaded and
   already materialized cases.
4. On 203, preserve both scopes and all temp/backup directories before any
   retry. Compare file contents and locks before cleanup.
5. Compare `Rename(stage, destination)` and held-original deletion behavior
   on A600's filesystems separately.
6. Repeat CLEAR on a disposable icon, reboot, then verify persistence and
   unaffected metadata.
7. Verify actual Workbench launch and refresh with a harmless test launcher.

## 11. Structured findings

### F-001 — SAVE reports active failure although active is already supplied

- Severity: Critical / release-blocking until transaction model is verified
- Reproduction status: NOT REPRODUCED for DOS 203; PARTIALLY REPRODUCED for state timing
- Expected behaviour: report one coherent transaction result and verify each scope's requested state
- Observed behaviour: A600 reported active DOS 203 after archive success; both scopes later contained the requested tool
- Supporting evidence: supplied A600 report; linked WinUAE probe showed active becoming correct after persistent write
- Source: `icon_mutation_run`, `src/icon_mutation.c:651-698`
- Root cause: confirmed stale scope model; the exact 203 operation is unverified
- Responsibility: DefIconsCLI implementation defect plus AmigaOS/filesystem behavior
- Recommended correction: reclassify and verify linked state after archive write
- Confidence: High on reporting/model risk; low on exact 203 origin
- Regression test: dynamic alias after first phase

### F-002 — Committed replacement can be returned as failure

- Severity: High
- Reproduction status: CONFIRMED
- Expected behaviour: distinguish successful commit plus cleanup error from failed replacement
- Observed behaviour: destination held new tool; delete of protected original failed with DOS 222; low-level result was failure
- Supporting evidence: protected-file native probe
- Source: `icon_clone_amiga_install_icon`, `src/icon_clone_amiga.c:1181-1258`
- Root cause: failure after commit exits without a committed-success state
- Responsibility: DefIconsCLI implementation defect
- Recommended correction: committed-with-cleanup-error state and explicit recovery instructions
- Confidence: High
- Regression test: post-commit cleanup-failure injection

### F-003 — Temporary-name retry may retain ERROR_OBJECT_EXISTS

- Severity: Medium
- Reproduction status: NOT REPRODUCED
- Expected behaviour: a successful retry clears the preceding collision error
- Observed behaviour: source records IoErr 203 but can later return success without resetting it
- Supporting evidence: direct source trace; forced nearby collisions did not hit on WinUAE
- Source: `create_temp_directory`, `src/icon_clone_amiga.c:620-658`
- Root cause: `error_code_out` is assigned before retry and not cleared on success
- Responsibility: DefIconsCLI implementation defect (latent)
- Recommended correction: report the final attempt's result only
- Confidence: Medium
- Regression test: deterministic name collision

### F-004 — SETTOOL cannot clear a Default Tool

- Severity: High usability limitation
- Reproduction status: CONFIRMED
- Expected behaviour: explicit safe clear operation is possible
- Observed behaviour: empty TOOL rejected; a disposable direct install with NULL cleared it successfully
- Supporting evidence: `clear-cli.log` and `clear-probe.log`
- Source: `valid_tool_path`, `src/icon_mutation.c:128-143`; installer, `src/icon_clone_amiga.c:1118-1134`
- Root cause: interface validation represents only non-empty paths
- Responsibility: DefIconsCLI usability limitation
- Recommended correction: mutually exclusive CLEAR mode with an explicit null override
- Confidence: High
- Regression test: CLEAR APPLY/SAVE preserving all other metadata

### F-005 — Empty TOOL error is mislabelled as SETICON

- Severity: Medium
- Reproduction status: CONFIRMED
- Expected behaviour: accurate SETTOOL/type/mode diagnostic
- Observed behaviour: report showed operation SETICON and blank type
- Supporting evidence: `clear-cli.log`
- Source: validation-before-report initialization in `src/icon_mutation.c:359-405`
- Root cause: report fields assigned after the validating return
- Responsibility: DefIconsCLI diagnostic limitation
- Recommended correction: initialize report identity before validation
- Confidence: High
- Regression test: invalid SETTOOL request text and classification

### F-006 — Targa/TIFF outcomes are recognition-rule limitations

- Severity: Medium external limitation
- Reproduction status: CONFIRMED
- Expected behaviour: rules should match general valid image headers; current database does not
- Observed behaviour: 80x64 Targa/BE TIFF matched; 16x16 Targa/LE TIFF fell to `project`
- Supporting evidence: native hook logs for all four fixtures
- Source: native provider; DefIconsCLI calls it at `src/deficons_test_amiga.c:181-232`
- Root cause: installed rules are dimension/signature constrained
- Responsibility: Existing DefIcons recognition database limitation
- Recommended correction: external rule maintenance; no production DefIconsCLI rule editor
- Confidence: High
- Regression test: native identification fixtures pinned to database version

### F-007 — Standard SMUS reaches generic IFF, not SMUS

- Severity: Medium external limitation
- Reproduction status: CONFIRMED
- Expected behaviour: standard FORM SMUS gets `smus` where a valid rule exists
- Observed behaviour: current WinUAE identified `iff`
- Supporting evidence: `smus-test.log`; A600 report documents offset-24 installed behavior
- Source: native DefIcons provider, not DefIconsCLI matcher
- Root cause: installed recognition rule/version/path does not match this sample as `smus`
- Responsibility: Existing DefIcons recognition database limitation
- Recommended correction: external database review; optional provider diagnostic output
- Confidence: High for WinUAE result; database provenance differs from A600
- Regression test: standard FORM SMUS identify test

### F-008 — System path is genuinely unassigned on WinUAE

- Severity: Medium diagnostic/usability
- Reproduction status: CONFIRMED
- Expected behaviour: CHECK should resolve the stored path exactly
- Observed behaviour: `System:Prefs/Pointer` returned DOS 218; `SYS:` exists
- Supporting evidence: Assign output and `check.log`
- Source: `deficons_check_probe_tool_amiga`, `src/deficons_check_amiga.c:12-38`
- Root cause: different assignment names, not equivalent strings
- Responsibility: external configuration plus DefIconsCLI diagnostic limitation
- Recommended correction: offer candidate `SYS:` resolution only as diagnostic information, not automatic success
- Confidence: High
- Regression test: mounted SYS, absent System, with identical physical target

### F-009 — INFO can materialize active archive entries

- Severity: Medium operational/diagnostic
- Reproduction status: CONFIRMED
- Expected behaviour: report that active inspection may populate RAM under demand loading
- Observed behaviour: INFO lharc changed six active entries to eight; later TEST reads materialized three more
- Supporting evidence: before/after `List ENV:Sys`; `info-lharc.log`
- Source: `icon_resolver_probe_amiga`, `src/icon_resolver_amiga.c:373-488`
- Root cause: OS materialization on `GetDiskObject`, not an explicit DefIconsCLI write
- Responsibility: AmigaOS/filesystem behavior and DefIconsCLI diagnostic limitation
- Recommended correction: document side effect; consider persistent-first inventory-only APIs where possible
- Confidence: High
- Regression test: count active directory entries before/after an isolated read

### F-010 — Metadata preservation is good but not exhaustive by guarantee

- Severity: Low
- Reproduction status: CONFIRMED on representative WinUAE icon
- Expected behaviour: SETTOOL changes Default Tool only
- Observed behaviour: native harness preserved type, stack, flags, position, size, ToolTypes and extended image payloads
- Supporting evidence: `native-metadata.log`; all host mutation tests passed
- Source: `icon_clone_amiga_install_icon`, with test comparisons at `tests/test_icon_clone_amiga.c:257-472`
- Root cause: `GetDiskObject`/`PutIconTagList` preserves semantic content
- Responsibility: DefIconsCLI implementation (passing)
- Recommended correction: broaden representative format matrix; no immediate correction
- Confidence: High for tested format, medium for every icon.library implementation
- Regression test: retain classic, NewIcons and GlowIcon/ColorIcon cases

## 12. Release-blocking issues

F-001 is the potential release blocker. It does not yet have a verified 203
root cause, but the production CLI can report a failed operation when the
requested final state already exists through an external hardlink.
F-002 is also severe because a post-commit cleanup error is indistinguishable
from a failed replacement to callers.

Neither should be closed based only on read-back success. A genuine partial
failure, rollback failure or lost backup must remain visible.

## 13. Non-release-blocking enhancements

- Explicit SETTOOL CLEAR interface and accurate invalid-request reports.
- Separate unset-tool classifications in CHECK.
- Diagnostic operation names for AmigaDOS failures.
- Optional detailed native-recognition diagnostics, if the provider exposes them.
- Reduced materialization during active inventory operations.

## 14. External DefIcons database limitations

The following belong to the installed recognition database rather than the
DefIconsCLI implementation:

- Targa width/height-specific matching;
- missing little-endian TIFF signature;
- current SMUS rule/path selecting `iff` rather than `smus`;
- external application/filename constraints after a valid type is returned;
- datatype availability and datatype decoding being separate from recognition.

No recognition definition was modified.

## 15. Unresolved questions and limitations

- The precise A600 203 operation was not captured because the original
  output contains only the final DOS error.
- WinUAE's safe linked-root test was RAM-to-RAM, not RAM external hardlink to
  disk-backed ENVARC.
- Native Write/replace to the actual installed `ENV:`/`ENVARC:` environment
  was deliberately not attempted.
- Workbench refresh, Default Tool launch, and reboot persistence were not
  tested.
- A stock 68000 emulator run was not performed; the 68000 binary ran on the
  configured 68030.
- The minimal recognition fixtures establish rule behavior, not datatype
  decoding of complete image files.
- The A600 and WinUAE installed recognition databases may differ by content
  and history; their observed Targa/TIFF behavior matched.

## 16. Verification and restoration

Host validation:

- `make test`: passed with no failures.
- 324 passing `PASS`/suite/outcome markers in the saved host log.
- 68000 production build: current.

Native validation:

- disposable SETICON/SETTOOL/CLONEICON metadata harness: all 19 checks passed;
- independent and RAM-linked saves: both destinations valid;
- direct CLEAR writer: both destinations valid with unset Default Tool;
- protected held-original cleanup: DOS 222, correctly preserved as an
  anomalous committed state.

Restoration:

- `RAM:DefIcons203Investigation20261127` was deleted after logs were copied;
- `RAM:DefIconsCLI-v040-20261118` test root was deleted;
- five INFO/TEST materializations were deleted through exact `RAM:ENV/Sys`
  paths;
- `ENV:Sys` returned to its baseline six entries;
- `ENVARC:Sys/def_archive.info` remained present (822 bytes);
- no startup file, assignment, installed icon, preference database,
  recognition rule or memory location was modified;
- final `amiga_status` confirmed WinUAE remained running.

Final Git status contains no modified production files:

```text
?? test-output/A600-DefIcons-and-picture-datatypes.md
?? test-output/DefIconsCLI-A600-Findings-Investigation.md
?? test-output/DefIconsCLI-A600-investigation-20261127/
```

No commit or push was performed.

## 17. Evidence index

- `DefIconsCLI-A600-investigation-20261127/host-tests.log`
- `DefIconsCLI-A600-investigation-20261127/amiga-68000-build.log`
- `DefIconsCLI-A600-investigation-20261127/probe-build.log`
- `DefIconsCLI-A600-investigation-20261127/environment-baseline-and-restoration.log`
- `DefIconsCLI-A600-investigation-20261127/save203_probe.c`
- `DefIconsCLI-A600-investigation-20261127/independent-probe.log`
- `DefIconsCLI-A600-investigation-20261127/linked-probe.log`
- `DefIconsCLI-A600-investigation-20261127/protected-replacement.log`
- `DefIconsCLI-A600-investigation-20261127/clear-probe.log`
- `DefIconsCLI-A600-investigation-20261127/clear-cli.log`
- `DefIconsCLI-A600-investigation-20261127/native-metadata.log`
- `DefIconsCLI-A600-investigation-20261127/check.log`
- `DefIconsCLI-A600-investigation-20261127/info-lharc.log`
- `DefIconsCLI-A600-investigation-20261127/targa80-test.log`
- `DefIconsCLI-A600-investigation-20261127/targa16-test.log`
- `DefIconsCLI-A600-investigation-20261127/tiff-le-test.log`
- `DefIconsCLI-A600-investigation-20261127/tiff-be-test.log`
- `DefIconsCLI-A600-investigation-20261127/smus-test.log`

