# DefIconsCLI Release Acceptance Test

**Test date:** 26 November 2026  
**Candidate version:** 0.8.0  
**Recommendation:** **NOT READY FOR RELEASE**

## A. Test environment

### Native target

The first connection attempt was refused by the previously restarted local
endpoint. After the user restarted both WinUAE and the MCP server, the
mandatory identity check positively identified the configured target.

| Item | Verified value |
|---|---|
| Profile / address | WinUAE at `127.0.0.1` |
| AmigaOS | 3.2 |
| Kickstart | 47.111 |
| Workbench | 47.5 |
| CPU | 68030 with 68882 FPU |
| Chip RAM | 2,080,768 bytes total |
| Fast RAM | 268,435,456 bytes total |
| MMU | Not reported by `amiga_status` |
| `workbench.library` | 47.42, loaded |
| `icon.library` | 47.5, loaded |
| Active database | `ENV:deficons.prefs`, 2,752 bytes |
| Persistent database | `ENVARC:deficons.prefs`, 2,752 bytes |
| Equivalent SYS archive database | 2,752 bytes |

`ENV:` resolved to `RAM Disk:ENV`, and `ENVARC:` resolved to
`Workbench:Prefs/Env-Archive`. No fleet command or physical A600 connection
was made.

### Build and deployment

- Source revision before the uncommitted Stage 1/2 work: `dcab140`
- Forced build command: `make -f Makefile -B all`
- Target CPU: `68000`
- Production artifact: `build\DefIconsCLI`
- Artifact size: 140,320 bytes
- Deployed file SHA-256:
  `F450DDA0B837CC585B39EA415249795009A1741101A59FF3E78BA9A52EE84F77`

The binary was rebuilt from the current worktree and copied to the unique,
disposable `RAM:DefIconsAcceptance20261126B` directory. A copy retrieved from
WinUAE had the same SHA-256 as the host artifact.

The active and persistent databases captured before and after testing were
identical:

```text
3CE79C999844EC6DE265C97E050399753A82A2DEB70D142E1C12B07E7D8FDDBA
```

## B. Test results

| Test ID | Command or feature | Expected result | Actual result | Status |
|---|---|---|---|---|
| ENV-01 | Target identity | Exact WinUAE target and supported libraries | Expected 68030/3.2/47.5 target confirmed | PASS |
| ENV-02 | Database/icon inventory | Active/persistent data identified before modification | 2,752-byte databases and persistent icons inventoried | PASS |
| ENV-03 | Latest executable | Deployed executable matches current build | Hash matched exactly | PASS |
| CLI-01 | No arguments | Understandable error and correct help | Error plus complete usage; return 10 | PASS |
| CLI-02 | Unsupported command | Clear unsupported-command diagnostic | Clear diagnostic; return 10 | PASS |
| CLI-03 | Missing BACKUP argument | Required `FILE=` identified | Correct diagnostic and usage; return 10 | PASS |
| CLI-04 | Invalid LIST option | Invalid option identified | `Unsupported LIST mode: WAT`; return 10 | PASS |
| CLI-05 | Conflicting icon modes | Mutually exclusive modes refused | `at most one mode`; return 10 | PASS |
| CLI-06 | Missing database/type | DOS description or useful type error | DOS 205 `object not found`; unknown type; return 10 | PASS |
| DB-01 | `LIST` | Correct hierarchy and count | 124 types reported correctly | PASS |
| DB-02 | `LIST FLAT` | Type names only | 124 unique names, zero report fields | PASS |
| DB-03 | `LIST VERBOSE` | Detailed hierarchy | Completed; 7,023-byte report captured | PASS |
| DB-04 | `LIST ICONS` | Persistent inventory and terminology | 22,524-byte report completed without ENV probe warnings | PASS |
| DB-05 | `LIST INHERITED` | Correct inherited list | 97 inherited types reported | PASS |
| DB-06 | `CHECK TYPE=mp3` | Accurate single-type result | Zero errors/warnings/unverified; return 0 | PASS |
| DB-07 | Full `CHECK` / `CHECK VERBOSE` | Accurate findings and documented classification | 124 types, 0 errors, 2 warnings, 2 unverified; return 5 | PASS |
| DB-08 | `INFO TYPE=project` | Dedicated active/persistent icon | Correct Own resolution and metadata | PASS |
| DB-09 | `INFO TYPE=mp3` | Inherited active/persistent icon | Correct inherited `sound` resolution | PASS |
| DB-10 | Generic fallback | No unnecessary warning if used | No generic fallback existed in tested installation | NOT APPLICABLE |
| DB-11 | `TEST <file> EXPECT <type>` | Native result separate from inference | Text and `.info` cases both reported PASS | PASS |
| BAK-01 | Default-source BACKUP | Active database backed up and verified | 124 types, 2,752 bytes, verified | PASS |
| BAK-02 | Explicit-database BACKUP | Selected RAM database backed up | Source and destination correctly reported | PASS |
| BAK-03 | Existing backup | Overwrite refused | Clear existing-file error; return 10 | PASS |
| BAK-04 | Invalid destination parent | Clear destination diagnostic | Useful path and DOS 205, but no text description | PASS WITH MINOR ISSUE |
| RST-01 | Explicit disposable RESTORE | Selected destination restored and verified | 124 types, 2,752 bytes, one destination only | PASS |
| RST-02 | Corrupt backup | Safe refusal without output | Refused as truncated at byte 2748; return 10 | PASS |
| RST-03 | Installed active/persistent RESTORE | Verify only with recovery procedure | Not run; project rules prohibit installed writes in this test | NOT TESTED |
| INI-01 | Full `EXPORT INI` | Clean full database INI | 13,616-byte document with `TypeCount=124` | PASS |
| INI-02 | Targeted `EXPORT INI TYPE=mp3` | Clean, valid portable type | 138 bytes; host validator passed | PASS |
| INI-03 | Invalid type plus redirection | Error outside exported data | Shell-created file contained the error diagnostic | FAIL |
| IMP-01 | New type LAST | Correct 125-type output | FLAC inserted as final `sound` child | PASS |
| IMP-02 | New type FIRST | Correct first-child position | FLAC placed before `8svx` | PASS |
| IMP-03 | New type BEFORE/AFTER | Correct sibling position | BEFORE `wav` and AFTER `mp3` verified | PASS |
| IMP-04 | REPLACE existing type | Identity/position preserved | MP3 output byte-identical to source | PASS |
| IMP-05 | Invalid parent/reference | Safe, understandable refusal | Both rejected; return 10; no output | PASS |
| IMP-06 | Existing output | Overwrite refused | Clear protected-output error; return 10 | PASS |
| DEL-01 | Delete leaf FLAC | Valid 124-type output, source unchanged | Delete and import/delete byte identity passed | PASS |
| DEL-02 | Delete parent/missing type | Safe refusal | Clear reasons; no output; return 10 | PASS |
| DEL-03 | Existing output | Overwrite refused | Clear existing-file error; return 10 | PASS |
| ICO-01 | `CLONEICON TYPE=mp3 DRYRUN` | Correct inherited source and absent targets | `sound` identified; no files changed | PASS |
| ICO-02 | CLONEICON existing target | No overwrite | Existing `sound` icon protected; return 10 | PASS |
| ICO-03 | `SETICON` DRYRUN / USESOURCE | Source policy clear; no changes | Validation passed; no icon/tool changes | PASS |
| ICO-04 | `SETICON` DRYRUN / REPLACE | Existing tool preservation planned | Effective `sound` tool reported | PASS |
| ICO-05 | `SETTOOL` DRYRUN | Tool-only change; no icon changes | Valid and unavailable tools both handled clearly | PASS |
| ICO-06 | CLONEICON/SET APPLY/SAVE | Native active/persistent mutation | Not run because project policy prohibits installed icon writes | NOT TESTED |
| MSG-01 | Successful IMPORT/DELETE reports | Readable, non-interleaved text | Explicit-database Info line appeared mid-word/mid-label | FAIL |
| MSG-02 | DOS descriptions | Meaningful descriptions where available | Normal 205 descriptions worked; backup parent branch lacked text | PASS WITH MINOR ISSUE |
| MSG-03 | Progress noise | No progress messages | None observed | PASS |
| SAFE-01 | Installed databases | Unchanged byte-for-byte | ENV and ENVARC hashes matched before/after | PASS |
| SAFE-02 | Icon test targets | No unintended icons created | Active and persistent `def_mp3.info` remained absent | PASS |
| SAFE-03 | Cleanup | Disposable files removed | Exact RAM test directory removed; Amiga remained running | PASS |
| AUTO-01 | Production build | Complete without error | PASS | PASS |
| AUTO-02 | Main host suite | Complete without failure | Exit code 0 | PASS |
| AUTO-03 | JSON suite | Export/import regressions pass | Exit code 0 | PASS |

## C. Representative native Shell output

The following excerpts are actual captured Amiga Shell output.

### Configuration check

```text
DefIconsCLI 0.8.0 - Configuration Check

Database: RAM:DefIconsAcceptance20261126B/source.prefs

DATABASE
  Structure:             Valid
  Recognition types:     124
  Type hierarchy:        Valid

RESULT
  Errors:                0
  Warnings:              2
  Unverified:            2

No files modified.
```

### Native identification

```text
DefIconsCLI 0.8.0 - File Identification Test

File:              RAM:DefIconsAcceptance20261126B/flac.ini
Identification:    Identified
Identification hook: Available
Identified type:   ascii
...
Expected type:   ascii
Identified type: ascii
Result:          PASS

No files modified.
```

### Backup and restore

```text
DefIconsCLI 0.8.0 - Database Backup

Source:       RAM:DefIconsAcceptance20261126B/source.prefs
Destination:  RAM:DefIconsAcceptance20261126B/explicit-backup.prefs
Types: 124
Bytes copied: 2752
Verification: Passed

Status: Completed successfully
```

```text
DefIconsCLI 0.8.0 - Database Restore

Source:       RAM:DefIconsAcceptance20261126B/explicit-backup.prefs
Types: 124
Bytes restored: 2752
Verification: Passed

Status: Completed successfully
DefIcons may require a restart to load the restored rules.

Destinations
  RAM:DefIconsAcceptance20261126B/restored.prefs: Restored and verified
```

### Report-stream interleaving defect

This is actual successful `IMPORT INI ... BEFORE=wav` output:

```text
Output: RAM:DefIconsAcceptance20261126B/import-befDefIconsCLI: Info: Selected database: RAM:DefIconsAcceptance20261126B/source.prefs.
ore.prefs
Status: Completed successfully
```

The selected-database `Info:` line was also inserted between `Created and
verified` and the next result during REPLACE and DELETE reports.

### Redirected error contamination

After:

```text
DefIconsCLI EXPORT INI TYPE=not-a-type ... >export-invalid.ini
```

the failed command returned 10, and the redirected file contained:

```text
DefIconsCLI: Error: Unknown DefIcons type: not-a-type.
```

No illustrative output was substituted for native capture.

## D. Findings

### Release blockers

No crash, data corruption, installed-file damage or major functional failure
was observed.

### Important issues

1. **Successful IMPORT and DELETE reports can be interleaved with
   diagnostics.**

   With an explicit `DATABASE=`, the selected-database `Info:` message is
   written separately from the buffered human report. On the native target,
   it can appear inside a path, status or result label. The result remains
   correct, but successful reports are materially difficult to read and can
   be parsed incorrectly.

   Proposed correction: remove the redundant selected-database `Info:` line
   when the operation report already names the source, or emit diagnostics
   and the report through one ordered/explicitly flushed channel. Add native
   exact-output coverage for an explicit database.

2. **A failed redirected `EXPORT INI` writes a diagnostic into the target
   data file.**

   The successful full and targeted exports are clean, but a failed targeted
   export produced an error-text file. The command's return code was correct,
   yet a caller that relies on the redirected file after an error could
   mistake the diagnostic for exported data.

   Proposed correction: provide a genuinely separate native diagnostic
   destination that is not the redirection target, and leave failed export
   targets empty or absent. Add a native redirection regression for invalid
   type and invalid database cases.

These are important user-experience/data-output defects affecting the
Stage 1/2 objective. The transaction and command results themselves passed.

### Minor issues

1. The invalid BACKUP-directory case reports DOS 205 numerically but omits
   the available `object not found` text. Other tested 205/218 paths supplied
   native descriptions.
2. `tests/test_json_import.py` expected pre-Stage-1 headings and `INVALID:`.
   The stale expectations were updated to the approved 0.8.0 messages.
3. `git diff --check` emitted CRLF conversion warnings for two existing edited
   files, but no whitespace errors.

### Optional future enhancements

No optional feature is required for release. In particular, no `COMPARE`
command or progress-reporting feature was introduced.

## E. Automated regression results

### Production build

```text
make -f Makefile -B all
```

Result: PASS. Every production 68000 object and `build\DefIconsCLI` was
rebuilt from the current source.

### Main suite and host utilities

```text
make -f Makefile all test ^
  build\deficons_export_ini.exe ^
  build\deficons_validate_ini.exe ^
  build\deficons_merge_ini.exe ^
  build\deficons_export_json.exe ^
  build\deficons_validate_json.exe ^
  build\deficons_merge_json.exe
```

Result: PASS, exit code 0.

This covered CHECK, Workbench compatibility, identification, argument
parsing, backup/restore transaction tests, protected outputs, parser and
compatibility rules, icon resolution/cloning/mutation, serialization, INI
import/export, DELETE and merge semantics.

### JSON regressions

```text
make -f Makefile test-json test-json-import
```

Result: PASS, exit code 0. Two stale user-message assertions were corrected
before this successful rerun.

### Whitespace validation

```text
git diff --check
```

Result: PASS with CRLF conversion warnings only.

## F. Test cleanup

- The original active and persistent databases were read-only inputs.
- Both databases remained byte-for-byte unchanged.
- No existing default icon was modified.
- `ENV:Sys/def_mp3.info` and `ENVARC:Sys/def_mp3.info` remained absent.
- `RAM:DefIconsAcceptance20261126B` was removed recursively by its exact path.
- A final `RAM:` listing contained only the standard pre-existing entries.
- The final Amiga status reported the emulator still running.
- Host evidence copies remain only in the current Copilot session's artifact
  directory; they are not installed on the Amiga.

## G. Release readiness

### Recommendation: **NOT READY FOR RELEASE**

The candidate is functionally strong: the forced 68000 build passed, all host
regressions passed, native database and icon inspection was accurate, native
identification worked, backup/restore and all tested INI mutations were valid,
byte-identity and overwrite protections passed, and installed files remained
unchanged.

Release is nevertheless delayed by two important Stage 2 presentation/output
defects:

1. successful IMPORT/DELETE reports can be corrupted by interleaved
   diagnostics; and
2. a failed redirected INI export can place its error in the redirected data
   file.

These defects are small enough to correct without redesign, but they directly
affect the clarity and machine-readable-output goals of this release.

Native APPLY/SAVE icon mutations and live installed database restoration were
not performed because the project safety policy prohibits modifying the
installed ENV/ENVARC state during this acceptance run. Their transaction logic
was covered by the existing automated/native-backend tests, and the DRYRUN
plans were verified natively. This missing coverage limits final confidence
but is not the reason for the release recommendation.

After correcting and retesting the two important output-channel defects,
repeat the native IMPORT/DELETE/EXPORT captures and update this recommendation.

## H. Follow-up release acceptance (26 November 2026)

### Follow-up environment and deployment

The configured target was re-identified with `amiga_status` as `WinUAE` at
`127.0.0.1`, running AmigaOS 3.2, Kickstart 47.111, Workbench 47.5 and a
68030/68882. No physical Amiga or fleet-wide command was used.

The follow-up production 68000 build was deployed to the unique disposable
directory `RAM:DefIconsReleaseFix20261126C`. The host and guest-retrieved
executables were both 140,600 bytes with SHA-256:

```text
7A0CA5B58ECB7C67526A884C44473046021546E8DBDA2F79FAF703977470D604
```

The active and persistent databases were 2,752 bytes before and after testing.
All four retrieved copies had SHA-256:

```text
3CE79C999844EC6DE265C97E050399753A82A2DEB70D142E1C12B07E7D8FDDBA
```

### MSG-01 follow-up

The redundant successful-operation `Selected database` messages were removed
from IMPORT INI and DELETE. Their reports already name the exact source in
`Source database:`.

Native explicit-database BEFORE import, REPLACE and DELETE all completed with
return 0 and produced complete, non-interleaved reports. The BEFORE and DELETE
outputs named the expected explicit source paths and finished with the intact
`Output:` and `Status:` lines. A default-source FIRST import also returned 0 and
reported `Source database: ENV:deficons.prefs` without the duplicate line.

The MP3 REPLACE output was 2,752 bytes and byte-identical to the 124-type source.
The FLAC insert/delete result was also 2,752 bytes and byte-identical to the
source. A genuine REPLACE attempt for a missing FLAC type was refused with
return 10 and a visible diagnostic.

### INI-03 follow-up

The shared native diagnostic adapter now uses `dos.library/ErrorOutput()` only
when DOS V47 or newer is active, checks writes and flushes the borrowed handle,
and retains flushed C `stderr` as the compatible fallback on older DOS. This
does not close or replace a user handle.

Actual AmigaOS 3.2 Shell testing established that ordinary `>` redirects both
the command's `Output()` and `ErrorOutput()` to the same file. Therefore the
original ordinary-redirection result is intentional Shell stream merging, not
an exporter serialization defect, and cannot be made data-safe by application
stream selection alone:

| Invocation | Return | Redirected data content |
|---|---:|---|
| Unknown type with `>file` | 10 | 55-byte diagnostic |
| Missing database with `>file` | 10 | 146-byte diagnostic |
| Invalid export arguments with `>file` | 10 | 2,166-byte error and usage |

The verified safe Shell form for the supported OS is separate error
redirection:

```text
DefIconsCLI EXPORT INI TYPE=mp3 DATABASE=RAM:source.prefs >RAM:data.ini *>RAM:errors.txt
```

The `*>` spelling was accepted by this configured OS 3.2 Shell. The tested
`2>` and `?>` candidates were not error redirections; they remained command
arguments and generated the invalid-argument report.

With explicit `*>` separation:

| Case | Return | Data file | Error file |
|---|---:|---:|---:|
| Unknown type | 10 | 0 bytes | 55-byte useful error |
| Missing database | 10 | 0 bytes | 146-byte error with DOS description |
| Corrupt database | 10 | 0 bytes | 160-byte parse error |
| Invalid export arguments | 10 | 0 bytes | 2,166-byte error and usage |
| `LIST FLAT`, valid database | 0 | 716 bytes / 124 names | 0 bytes |
| `LIST FLAT`, missing database | 10 | 0 bytes | 146-byte error |

Normal unredirected failure also remained visible in the Shell capture. The
BACKUP, REPLACE and parser failures above supplied representative diagnostics
from the same adapter.

Successful exports remained clean and byte-identical to fresh host outputs:

| Export | Bytes | SHA-256 |
|---|---:|---|
| Full database | 13,616 | `079C40BF1F04094A6CCB004C6C95A4E3347300D455CD6AF3B673CA7FD2421B08` |
| MP3 type | 138 | `A1B4CC6B1201A864A7F10922545CC8ED73691769846DAA99608196B5DDA8269D` |

### BAK-04 / MSG-02 follow-up

The BACKUP output-protection parent-inspection branch now uses the shared DOS
description helper after retaining the captured error. A nonexistent parent
returned 10 and natively reported:

```text
DefIconsCLI: Error: Cannot access the backup directory RAM:DefIconsReleaseFix20261126C/missing-parent/backup.prefs.
  DOS error: 205 (object not found).
```

### Build and cleanup

The forced 68000 production build, complete main host suite, all existing host
utilities, `test-json`, and `test-json-import` passed. `git diff --check`
reported no whitespace error; only the previously noted CRLF conversion
warnings were emitted for two existing edited source files.

The follow-up added no transaction, parser, merge, resolution or return-code
changes. `RAM:DefIconsReleaseFix20261126C` was the only disposable guest
directory used. The final status still reported WinUAE running. The installed
active and persistent database hashes were unchanged.

### Updated release recommendation

**READY FOR RELEASE WITH MINOR KNOWN ISSUES**

MSG-01 is corrected and natively verified. INI-03 is corrected for the
separate diagnostic channel supported by the OS 3.2 Shell and natively verified;
ordinary `>` deliberately merges stdout and diagnostic output on this Shell,
so callers must use `*>` when machine-readable data and failures must remain
separate. BAK-04 now includes the DOS description.

Native APPLY/SAVE mutations and live installed RESTORE remain intentionally
untested because installed ENV/ENVARC writes are prohibited. No test in this
follow-up justified claiming broader coverage of those operations.
