# BACKUP and RESTORE WinUAE JIT comparison

Run date: 25 November 2026

## Classification

**PASS WITH JIT DISABLED**

All 300 cycles completed successfully with correct binary verification and no
observed Software Failure. This strengthens the case for investigating WinUAE
JIT, execution speed or timing effects, but it does not prove that JIT caused
the original exception and does not classify the original DefIconsCLI defect as
fixed.

## Environment

`amiga_status` positively identified the intended saved `WinUAE` target at
`127.0.0.1` before testing:

- AmigaOS 3.2;
- Kickstart 47.111;
- Workbench 47.5;
- 68030 with 68882;
- 2 MB Chip RAM and 256 MB Fast RAM;
- expected MMU-disabled test setup, not exposed by `amiga_status`;
- Exec 47.10.

Installed component checks returned Workbench `47.42` and icon.library
`47.5`. DOS is ROM-resident and `Version LIBS:dos.library FULL` did not find a
disk library file; its loaded version was not independently obtained during
this run. No physical A600 was contacted.

The user confirmed that WinUAE JIT had been manually disabled and the emulator
rebooted. The available Amigent diagnostics did not expose the live JIT flag,
so this setting is **user-confirmed, not independently tool-verified**. CPU
speed remained the requested fastest-possible configuration, also user-
confirmed. The host registry identified the installed emulator as WinUAE
6.1.0 Public Beta 22 (2026.11.14), but the registry did not expose the current
live configuration.

The first Amigent session locked up before any stress operation or disposable
write began. The user restarted the emulator, and the successful run started
from a verified clean boot. This restart is an additional difference from the
original run.

## Executable and fixtures

The production executable remained unchanged:

- size: 123,592 bytes;
- SHA-256:
  `AEBB5D5C1145036B632887B3301F85A71499A33E4F7443D34D1731EFB745DC83`.

It was transferred to
`RAM:DefIconsJITOff-20261125/build/DefIconsCLI`, downloaded again, and matched
the host executable byte-for-byte and by SHA-256.

The stress inputs were:

| File | Bytes | SHA-256 |
|---|---:|---|
| `tests/DefIconsSetting` | 2,752 | `3CE79C999844EC6DE265C97E050399753A82A2DEB70D142E1C12B07E7D8FDDBA` |
| `tests/fixtures/68000/deficons-125-flac.prefs` | 2,776 | `18C37E02D0A0523259C5BED2EDB8A329FE02E687843F6EA3BB2B9CA1A94B3359` |

Both fixtures were downloaded from the guest before execution and matched
their host hashes.

## Procedure

The run used the existing
`tests/DefIconsCLI_Backup_Restore_Stress.rexx` harness without changing the
BACKUP/RESTORE workflow:

1. copy `DefIconsSetting` to `Loops/original.prefs`;
2. copy the 125-type fixture to `Loops/destination.prefs`;
3. for every cycle, delete the previous backup if present;
4. run production `BACKUP` from `original.prefs` to `backup.prefs`;
5. run production `RESTORE` from `backup.prefs` into `destination.prefs`;
6. stop on any unexpected production return code.

The improved harness retained phase markers before and after cleanup, BACKUP
and RESTORE. A disposable `RAM:` root kept the workflow on the same storage
type as the original stress test. No wait, delay, database-size, transaction
or production instrumentation change was introduced.

The native launch script initially used CRLF and failed with `bad number`
before executing the stress harness. It was normalized to LF, matching the
Amiga script convention, and rerun. That preliminary launch created job 1 but
did not invoke DefIconsCLI. The retained host script uses repository line
endings; the downloaded `*.guest.script` is the exact 344-byte LF version that
executed.

## Results

The completed job's native markers reported:

- start: 25-Nov-2026 11:30:05;
- end: 25-Nov-2026 11:30:47;
- elapsed: 42 seconds;
- requested cycles: 300;
- completed cycles: 300;
- successful BACKUP operations: 300;
- successful RESTORE operations: 300;
- production BACKUP verification messages: 300;
- production RESTORE destination verification messages: 300;
- unexpected production return codes: 0.

The first cleanup returned 5 because no prior backup existed. That is the
expected initial state and is not a BACKUP or RESTORE failure. Every later
cleanup returned 0.

The production transcript contains 300 `Backup completed successfully.`
messages and 300 `Database files restored successfully.` messages. The ARexx
completion record is `RXRC=0`.

Final binary results:

- `original.prefs`: 2,752 bytes, original hash;
- `backup.prefs`: 2,752 bytes, original hash;
- `destination.prefs`: 2,752 bytes, original hash.

No temporary `DBK` recovery directory or unexpected recovery file remained in
the disposable loop directory.

## Tasks and resources

The pre-run task inventory contained no `DefIconsCLI` process. The post-run
inventory also contained no `DefIconsCLI` process, and the normal DefIcons,
RexxMaster and related system tasks remained. Public ARexx ports were
unchanged.

The direct `Avail` baselines were:

| Measurement | Before | After | Change |
|---|---:|---:|---:|
| Chip free | 2,064,272 bytes | 2,064,272 bytes | 0 |
| Chip largest | 2,064,080 bytes | 2,064,080 bytes | 0 |
| Fast free | 260,565,720 bytes | 260,207,768 bytes | -357,952 bytes |
| Fast largest | 260,553,480 bytes | 259,825,352 bytes | -728,128 bytes |

The disposable executable, fixtures, 66,203-byte progress log, 127,297-byte
transcript, Amigent job state and normal operating-system activity remained
in Fast/RAM-backed storage. The changes are therefore not a clean leak
measurement. They do not demonstrate a leak or prove its absence.

Amigent continued to report job 2 as `running` after the native end marker and
closed result files were present. No corresponding stress process or
`DefIconsCLI` task remained. A Ctrl-C cleanup was sent to the stale job, but
the tracker still reported it as running and retained one `PIPE` process.
This is classified as an Amigent job-tracking/output-pipe issue, not a
DefIconsCLI failure, because the stress harness and shell completion files
were closed and the full operation log ended at cycle 300.

The prior `amiga_loaded` inventory attempt timed out during the pre-test
session and contributed to the emulator lock-up; no successful loaded-library
count baseline was available for this run.

## Crash monitoring

Periodic checks found:

- no retained `DefIconsCLI` task;
- no Software Failure requester;
- no `80000004` or illegal-instruction message in available screen text;
- normal emulator-running status;
- no blocked production operation in the completed phase log.

`amiga_screenshot` again failed at the MCP image-serialization boundary. No
screenshot inspection is claimed. Screen-text and
`amiga_software_failure` checks succeeded as complementary evidence, with the
known limitation that picture-drawn requester details may be absent.

## Direct comparison

| Measurement | Original JIT enabled | New JIT disabled |
|---|---:|---:|
| CPU | 68030 with 68882 | 68030 with 68882 |
| CPU speed | Fastest possible, user-confirmed | Fastest possible, user-confirmed |
| JIT | Enabled, user-confirmed | Disabled, user-confirmed |
| Executable SHA-256 | `AEBB...DC83` | `AEBB...DC83` |
| Requested cycles | 300 | 300 |
| Completed cycles | 26 | 300 |
| BACKUP failures | Crash during next BACKUP/verification phase | 0 |
| RESTORE failures | None before crash; 26 completed | 0 |
| Software Failure | `80000004`, illegal instruction | None observed |
| Final database integrity | Historical retained evidence incomplete for cycle 27 | Original 2,752-byte hash on source, backup and destination |
| Resource result | Inconclusive | Inconclusive; retained test/job data confounds deltas |
| Overall result | FAIL / STOPPED | PASS WITH JIT DISABLED |

## Interpretation

The same production executable that failed after 26 cycles with JIT enabled
completed 300 alternating BACKUP/RESTORE cycles with JIT disabled. This is
significant comparative evidence that the original failure depends on at
least one condition that differed between the runs.

It does not isolate JIT as the root cause. The new run followed a clean
emulator restart, used improved phase logging, ran with a known wrapper/job
difference, and was observed after an infrastructure lock-up/restart. The
original exact exception PC and registers were never recovered, and the
original guest state cannot be recreated from the new evidence.

No production code, compiler setting or transaction behavior was changed.
The original crash remains **unexplained / not independently reproduced**.
It is retained as a documented known issue rather than a basis for a
restriction or speculative DefIconsCLI correction. A typical user is unlikely
to execute 600 database backup and restoration commands in 42 seconds, which
is relevant when prioritizing further investigation without excusing the
failure.
