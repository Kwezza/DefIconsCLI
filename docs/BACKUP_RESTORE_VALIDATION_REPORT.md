# BACKUP and RESTORE host validation report

Validation date: 25 November 2026; protected-output update 26 November 2026

## Scope

This milestone validates the production BACKUP and RESTORE transaction
implementation on the host. It does not perform native Amiga testing, alter
installed `ENV:` or `ENVARC:` data, activate DefIcons, or edit a database
through a separate test implementation.

The executable test is `tests/test_backup_restore.c`. It links the production
sources `src/deficons_backup_amiga.c`, `src/deficons_database.c` and
`src/deficons_parser.c` with the host DOS backend in `tests/host_dos`. The
backend implements the AmigaDOS file operations used by the production code
against isolated host directories and injects deterministic failures.

Return code in the matrix is the direct `DeficonsBackupStatus` value:

- `0`: `DEFICONS_BACKUP_OK`, mapped to CLI return code 0;
- `1`: `DEFICONS_BACKUP_ERROR`, mapped to CLI return code 10.

`DEFICONS_BACKUP_OUT_OF_MEMORY` was not selected by these filesystem cases.

## Commands

```text
make test-backup-restore
make test
make all
```

The focused target executed:

```text
tests\test_backup_restore.exe tests\DefIconsSetting tests\fixtures\68000\deficons-125-flac-corrected.prefs
```

The 26 November 2026 protected-destination update extends this report:
49 of 49 BACKUP/RESTORE scenarios and 9 of 9 full-command IMPORT/DELETE
output-protection scenarios passed. The complete `make test` host suite
passed. `make all`, the native BACKUP harness and native diagnostic links
compiled for VBCC 68000 without warnings.

## Production defects found

1. `prepare_destination` cleared the `RestoreDestination` containing the path
   passed by its caller, so a valid RESTORE path became empty before
   transaction preparation. The path is now copied before clearing the
   structure.
2. A staged replacement was not marked for cleanup until after verification.
   Verification failure therefore left the non-empty staging directory behind.
   The stage is now tracked immediately after a successful close.
3. Rollback cleared `committed` even when deleting a newly installed
   destination failed. That allowed a second deletion attempt and could
   misrepresent the retained state. The state now clears only after successful
   deletion.
4. Implicit RESTORE did not reject a backup that was also an ENV or ENVARC
   destination. Alias checks now cover every destination and compare physical
   parents even when the destination file is absent.
5. BACKUP protected only complete existing files. It could create an absent
   ENV, ENVARC or SYS archive preferences file. The shared parent/final-name
   validator now refuses these paths before staging.

## Test matrix

`Source` and `Backup` mean byte-for-byte preservation of those user-controlled
files. `Destination` means the expected installed or restored state.
`Rollback: N/A` means no committed destination required rollback.

| Test scenario | Expected result | Actual result | RC | Source preservation | Backup preservation | Destination verification | Rollback verification | Status |
|---|---|---|---:|---|---|---|---|---|
| BACKUP success | New backup equals source; source unchanged | Exact equality; temporary directory removed | 0 | PASS | PASS (new) | PASS | N/A | PASS |
| BACKUP existing file | Reject without overwrite | Existing bytes retained | 1 | PASS | PASS (existing) | N/A | N/A | PASS |
| BACKUP missing source | Reject without output | No backup created | 1 | N/A | PASS (absent) | N/A | N/A | PASS |
| BACKUP corrupted source | Reject invalid database | Corrupt source retained; no backup | 1 | PASS | PASS (absent) | N/A | N/A | PASS |
| BACKUP inaccessible destination | Reject before staging | No output; source retained | 1 | PASS | PASS (absent) | N/A | N/A | PASS |
| BACKUP source/destination alias | Reject | Source retained | 1 | PASS | PASS (same file) | N/A | N/A | PASS |
| BACKUP partial staged write | Fail and clean stage | Failure injected; no output or stage | 1 | PASS | PASS (absent) | N/A | N/A | PASS |
| BACKUP staged verification failure | Fail and clean stage | Read fault; no output or stage | 1 | PASS | PASS (absent) | N/A | N/A | PASS |
| BACKUP final rename failure | Fail and clean stage | Rename fault; no output or stage | 1 | PASS | PASS (absent) | N/A | N/A | PASS |
| BACKUP final verification failure | Remove unverified final output | Read/open fault; final output removed | 1 | PASS | PASS (absent) | PASS (absent) | N/A | PASS |
| BACKUP logical installed path | Refuse existing or absent ENV/ENVARC/SYS path | Case-insensitive refusal before staging | 1 | PASS | PASS | PASS (unchanged/absent) | N/A | PASS |
| BACKUP physical protected parent | Refuse ENV/ENVARC roots and SYS archive name | Exact parent `LOCK_SAME` plus SYS filename | 1 | PASS | PASS | PASS (absent) | N/A | PASS |
| BACKUP alternative protected assignment | Refuse parent aliases | Shared DOS lock identity matched | 1 | PASS | PASS | PASS (absent) | N/A | PASS |
| BACKUP unavailable protected root | Continue only when the root is genuinely missing | Ordinary output succeeds; unexpected inspection errors refuse | 0/1 | PASS | PASS | PASS | N/A | PASS |
| RESTORE over existing database | Replace with exact backup | Existing destination replaced | 0 | N/A | PASS | PASS | N/A | PASS |
| RESTORE to missing database | Create exact destination | Destination created | 0 | N/A | PASS | PASS | N/A | PASS |
| RESTORE over corrupted database | Replace corrupted destination | Exact backup installed | 0 | N/A | PASS | PASS | N/A | PASS |
| RESTORE over truncated database | Replace truncated destination | Exact backup installed | 0 | N/A | PASS | PASS | N/A | PASS |
| RESTORE repeatedly | Immutable backup remains reusable | Two restores both exact | 0 | N/A | PASS | PASS | N/A | PASS |
| RESTORE corrupted backup | Reject without destination change | Backup and destination retained | 1 | N/A | PASS | PASS (original) | N/A | PASS |
| RESTORE explicit alias | Reject | Backup/source retained | 1 | N/A | PASS | PASS (same file) | N/A | PASS |
| RESTORE implicit active alias | Reject backup aliased with ENV | ENV retained; ENVARC not touched | 1 | N/A | PASS | PASS (original) | N/A | PASS |
| RESTORE temporary cleanup | Remove all staging artifacts | No `DBK` directory remained | 0 | N/A | PASS | PASS | N/A | PASS |
| ENV/ENVARC identical originals | Restore both from backup | Both exact; order recorded | 0 | N/A | PASS | PASS both | N/A | PASS |
| ENV/ENVARC different originals | Restore independently | Both exact; ENVARC committed first | 0 | N/A | PASS | PASS both | N/A | PASS |
| Missing active database | Create ENV; update ENVARC | Both exact | 0 | N/A | PASS | PASS both | N/A | PASS |
| Missing persistent database | Update ENV; create ENVARC | Both exact | 0 | N/A | PASS | PASS both | N/A | PASS |
| Corrupted active database | Replace ENV; update ENVARC | Both exact | 0 | N/A | PASS | PASS both | N/A | PASS |
| Corrupted persistent database | Update ENV; replace ENVARC | Both exact | 0 | N/A | PASS | PASS both | N/A | PASS |
| Aliased ENV/ENVARC destinations | Treat absent aliased pair as one destination | One replacement; operation succeeds | 0 | N/A | PASS | PASS | N/A | PASS |
| Explicit DATABASE isolation | Change only explicit path | ENV and ENVARC originals retained | 0 | N/A | PASS | PASS explicit and defaults | N/A | PASS |
| Fault: recovery-copy creation | Fail before commit; clean temporary files | Injected create fault; original retained | 1 | N/A | PASS | PASS (original) | PASS (unchanged) | PASS |
| Fault: recovery-copy verification | Fail before commit; clean temporary files | Injected read fault; original retained | 1 | N/A | PASS | PASS (original) | PASS (unchanged) | PASS |
| Fault: staged replacement creation | Fail before commit | Injected open fault; original retained | 1 | N/A | PASS | PASS (original) | PASS (unchanged) | PASS |
| Fault: staged replacement write | Fail on partial write; clean stage | Injected partial fault; original retained | 1 | N/A | PASS | PASS (original) | PASS (unchanged) | PASS |
| Fault: staged replacement verification | Fail and remove unverified stage | Injected read fault; no stage retained | 1 | N/A | PASS | PASS (original) | PASS (unchanged) | PASS |
| Fault: destination replacement | Roll back existing held file | Rename fault; original restored | 1 | N/A | PASS | PASS (original) | PASS | PASS |
| Fault: final destination verification | Roll back committed replacement | Verification fault; original restored | 1 | N/A | PASS | PASS (original) | PASS | PASS |
| Fault: ENV after ENVARC replacement | Roll back both distinct originals | ENV stage fault; ENV and ENVARC originals restored | 1 | N/A | PASS | PASS both originals | PASS | PASS |
| Rollback existing destination | Restore pre-operation bytes | Existing original restored exactly | 1 | N/A | PASS | PASS (original) | PASS | PASS |
| Rollback newly created destination | Restore original absence | Destination absent; stage cleaned | 1 | N/A | PASS | PASS (absent) | PASS | PASS |
| Rollback existing failure | Error; retain held/recovery copies; report locations | Rollback failed; original copies retained and path reported | 1 | N/A | PASS | FAIL (manual recovery required) | FAIL (injected, expected) | PASS |
| Rollback new failure | Error; explain original absence and retained destination | Installed file remained after delete fault; backup retained | 1 | N/A | PASS | FAIL (manual cleanup required) | FAIL (injected, expected) | PASS |

The two final scenarios are marked PASS because their expected result is a
detected rollback failure with retained/manual-recovery state, not a successful
rollback. Their command status remained 1 and no success text was emitted.

## Coverage assessment

Before this milestone, `tests/test_backup_args.c` tested only argument
validation. It did not open, copy, verify, rename, delete, restore or roll back
any file. The new 39-scenario executable covers all requested BACKUP, RESTORE,
dual-destination and mandatory fault-injection stages using the production
transaction functions.

The current protection milestone adds `test_import_output_protection.c` for
production IMPORT/DELETE validation, including logical and physical aliases,
source and INI aliases, existing protected files, legitimate unrelated
outputs, genuinely missing protected roots and unexpected protected-parent
inspection errors. Native Amiga validation remains outside this milestone as
required.

## Build result

The updated production executable `build/DefIconsCLI` was cross-compiled for
68000 with VBCC on 26 November 2026:

- Size: 132,808 bytes
- SHA-256: `0BD5503529816E3D8DB5CE558687A6C8E2F68E5ED755A5C72E625BC963A039B6`
- Compiler warnings: none

## Native WinUAE validation

Native run: 25 November 2026  
Run evidence: `test-output/amiga-68000/backup-restore-20261125A/`

The target was positively identified by `amiga_status` as the saved `WinUAE`
profile at `127.0.0.1`, running AmigaOS 3.2, Kickstart 47.111, Workbench
47.5 and a 68030 with 68882 FPU. Available RAM at the start was 2,064,272
bytes Chip and 261,972,968 bytes Fast. No physical A600 was contacted.

The production executable was transferred to a disposable `RAM:` staging
directory and downloaded again. Both copies were 123,592 bytes with SHA-256
`AEBB5D5C1145036B632887B3301F85A71499A33E4F7443D34D1731EFB745DC83`.

The installed component inventory reported:

- Workbench library 47.42;
- DOS library 47.30;
- Exec 47.10;
- icon.library 47.5;
- `ENV:` at `RAM Disk:ENV`;
- `ENVARC:` at `Workbench:Prefs/Env-Archive`;
- a running `DefIcons` task and public `DEFICONS`/`deficons` ARexx ports.

### Native functional matrix

| Area | Executed | Passed | Failed / blocked | Result |
|---|---:|---:|---:|---|
| Explicit BACKUP cases | 13 | 13 | 0 | PASS |
| Write-protected BACKUP destination | 1 | 0 | 1 inconclusive | NOT TESTED: rejection was attributable to the existing destination before protection semantics were exercised |
| Physical-alias BACKUP | 1 | 0 | 1 blocked | BLOCKED: `MakeLink` produced an unusable link and the source alias was not openable |
| RESTORE cases | 14 | 14 | 0 | PASS |
| RAM write-protection RESTORE | 1 | 0 | 1 inconclusive | NOT TESTED: `Protect -D -W` was unsuitable on the RAM target |
| Offline edit/recovery workflow | 10 steps | 10 command paths completed | 0 | PASS with CHECK RC 5 caused by the guest's absent/corrupt icon environment, not database structure |
| Native fault/rollback harness | 8 scenarios | 8 | 0 on the first isolated run | PASS for those scenarios; a later dual-root distinct-content refinement was not rerun because the stress crash suspended the guest |
| Default installed database BACKUP | 1 | 1 | 0 | PASS, byte-identical and read-only |
| Successful stress | 60 cycles | 60 | 0 | PASS: 10/10 and 50/50 |
| Extended stress | 300 requested | 26 completed | Crash in next cycle | FAIL / STOPPED |

All successful explicit BACKUP results were downloaded and compared
byte-for-byte with their sources. All successful explicit RESTORE destinations
were downloaded and matched the original 2,752-byte database, SHA-256
`3CE79C999844EC6DE265C97E050399753A82A2DEB70D142E1C12B07E7D8FDDBA`.
The added and replaced backups also matched their 2,776-byte sources.

The reusable workflow backup restored the original database byte-for-byte and
the original INI export byte-for-byte. Reusing the same backup succeeded.
CHECK reported database structure and hierarchy as valid; its RC 5 reflected
icon/default-tool findings in the disposable test environment.

The default BACKUP selected `ENV:deficons.prefs`. Its backup, the active
installed file and the persistent installed file were all 2,752 bytes with
the same original-database SHA-256. No installed database was modified.

### Native crash during 300-cycle stress

The first 10-cycle and 50-cycle stress passes each completed with `backup-rc=0`
and `restore-rc=0` for every cycle. During the subsequent 300-cycle pass the
ARexx progress file reached exactly 26 completed records (886 bytes, including
the 300-cycle header). No successful record was written for cycle 27.

The guest then displayed a Software Failure for `build/DefIconsCLI`:

- error: `80000004`, illegal instruction;
- Workbench/AmigaOS remained running;
- no whole-guest reboot was requested or performed;
- the user selected Suspend after preserving the requester;
- the job and crashed child subsequently remained blocked.

Amigent captured the suspended task with 17,646 bytes in use from a 32,768-byte
stack. Its return addresses included:

- `407C39C2`, `build/DefIconsCLI hunk 0 +$4342`;
- `407C3810`, `build/DefIconsCLI hunk 0 +$4190`.

The live disassembly at `+$4342` is in the production BACKUP verification
read loop, immediately after `dos.library/Read`. A regenerated link map places
both offsets inside `src/deficons_backup_amiga.c`. The suspended process was
waiting in DOS when inspected, so these offsets are preserved caller evidence,
not a verified faulting PC. The stress output for cycle 27 remained locked by
the suspended process.

The exact offsets have since been mapped against a byte-identical relink of
the production executable:

- `+$4342` is `move.l d0,d6`, immediately after `Read` returns in
  `output_bytes_equal`;
- `+$4190` is `cmp.l d0,a3`, immediately after `Write` returns in
  `write_all`.

Neither address contains an illegal instruction. The functions are separate,
so the two values are stack-return evidence rather than a verified direct
caller/callee chain. The current WinUAE endpoint later refused Amigent
connections before the target identity could be reconfirmed, so the actual
exception PC, exception registers and complete stack remain unavailable.
See `docs/BACKUP_RESTORE_CRASH_INVESTIGATION.md` for the exact executable map,
hypotheses and reproduction requirements.

Because the guest was also in use by the user and the requester was noticed
some time after appearing, the exact external trigger cannot be attributed
solely to the test from the available evidence. Nevertheless, the production
CLI did crash during its own backup verification, so native repeated-operation
stability was not established by that run. The controlled clean-boot
300-cycle reproduction described below later passed with JIT disabled. The
original JIT-enabled exception still lacks a captured fault PC, so this
successful comparison does not establish a production correction.

### ENV/ENVARC findings and limitations

Read-only native inspection established distinct physical assignments
(`RAM Disk:ENV` and `Workbench:Prefs/Env-Archive`) and equal installed active
and persistent database contents. It did not establish on-demand
materialisation, cache invalidation or divergent live contents because writing
scratch files into installed ENV/ENVARC assignments was outside the authorized
disposable `RAM:` test boundary.

The native transaction harness exercised isolated active and persistent roots
under `RAM:`, including failure after persistent replacement. Its first 8
scenarios passed, but the requested distinct-original dual-destination rerun
was not completed after the crash. Earlier host tests cover distinct originals
and the required ENVARC-before-ENV ordering; those host results are not claimed
as native evidence.

### Outstanding native work

- Correlate the original crash with live WinUAE JIT or timing state.
- Capture the actual fault PC and complete cycle-27 output.
- Re-run the native rollback harness with distinct ENV/ENVARC originals.
- Obtain a conclusive write-protected filesystem case outside RAM.
- Verify a true physical path alias.
- Open representative restored databases in the official preferences editor
  and inspect hierarchy/rule recovery.
- Complete task/port/library/resource comparison after stress without a
  suspended crashed process.
- Perform a controlled activation experiment. The currently observed
  `DEFICONS` ARexx ports and `LoadSeg`-based reader evidence do not establish a
  supported reload command.

### Controlled 300-cycle rerun with JIT disabled

On 25 November 2026, the same 123,592-byte production executable was retested
from a clean WinUAE boot after the user disabled JIT. The setting was
user-confirmed because Amigent did not expose the live JIT flag. The exact
SHA-256 was
`AEBB5D5C1145036B632887B3301F85A71499A33E4F7443D34D1731EFB745DC83`.

All 300 alternating BACKUP and RESTORE cycles completed. Every production
return code was zero, with 300/300 backup verifications and 300/300
destination verifications. The original input, final backup and final restore
destination were all 2,752 bytes with SHA-256
`3CE79C999844EC6DE265C97E050399753A82A2DEB70D142E1C12B07E7D8FDDBA`.
No `DefIconsCLI` task or Software Failure remained, and no transaction recovery
artifact was retained.

The run is classified **PASS WITH JIT DISABLED**. It does not prove that JIT
caused the earlier exception because the clean reboot and improved monitoring
changed additional variables. Screenshot serialization failed, so no visual
inspection is claimed. Full comparative evidence is in
`docs/BACKUP_RESTORE_JIT_COMPARISON_REPORT.md`.

## Native milestone classification

`READY WITH KNOWN LIMITATIONS`

BACKUP and RESTORE passed the single-operation and 10/50-cycle native tests,
and the same executable then passed 300/300 cycles with JIT disabled. The
original JIT-enabled 300-cycle exception remains unexplained. Live
installed-database restoration and recognition-rule activation remain awaiting
verification, resource comparisons are inconclusive, and the
distinct-original native rollback refinement has not been completed.

The exact reported addresses have been mapped and ruled out as illegal
instructions in the retained binary, but the original fault PC and exception
context remain unknown. No production change is classified as a fix, and the
JIT-disabled pass is comparative evidence only. The much higher-intensity
stress workload completed 600 database commands in 42 seconds, whereas typical
use is expected to involve one backup and a small number of subsequent
operations.

| Area | Classification |
|---|---|
| BACKUP functionality | Verified |
| RESTORE functionality on disposable databases | Verified |
| Transaction integrity | Verified for tested scenarios |
| Rollback mechanisms | Verified for tested scenarios |
| Native stability with JIT disabled | Verified for tested workload |
| Native stability with JIT enabled | Unresolved intermittent exception |
| Resource leak assessment | Inconclusive |
| Live installed database restoration | Awaiting verification |
| DefIcons recognition rule activation | Awaiting verification |

The retained crash investigation and diagnostics remain available for future
investigation. No JIT restriction, artificial delay or compiler-setting
change is introduced.
