# Native component diagnostics report

Run date: 25 November 2026

## Outcome

Stage A and Stage B component diagnostics passed on the supported WinUAE
AmigaOS 3.2 target. The production transaction isolation harness also passed
all eight injected rollback scenarios. No original-crash recurrence occurred
in these isolated components.

This does **not** classify the original intermittent `80000004` exception as
fixed. It narrows the next useful investigation to interactions above the
tested runtime, bounded DOS I/O, comparison, parser and staged-transaction
components.

## Environment

`amiga_status` positively identified the intended saved `WinUAE` target at
`127.0.0.1`:

- AmigaOS 3.2;
- Kickstart 47.111;
- Workbench 47.5;
- 68030 with 68882;
- 2 MB Chip RAM and 256 MB Fast RAM;
- MMU state unchanged.

No physical A600 was contacted. Diagnostics used:

- `RAM:DefIconsNativeDiag-20261125` for RAM-backed cases;
- `Work:DefIconsNativeDiag-20261125` for disk-backed cases;
- `RAM:DefIconsBackupNative-20261125B` for the transaction harness.

The original
`RAM:DefIconsBackupNative-20261125/User/DBK...` retained recovery directory
was not deleted or modified.

Every transferred diagnostic executable and the parser fixture was downloaded
again and SHA-256 matched its source. Progress evidence is retained under
`test-output/amiga-68000/native-components-20261125/`.

## Build configuration

All native diagnostics used the production settings:

```text
+aos68k -c99 -cpu=68000 -O2 -size
```

Linking used the production `-final -lamiga -lauto` configuration. The normal
production executable remained 123,592 bytes with SHA-256:

```text
AEBB5D5C1145036B632887B3301F85A71499A33E4F7443D34D1731EFB745DC83
```

`TestVerify` and `TestCopy` call the actual production `output_bytes_equal`
and `copy_file` functions through wrappers compiled only by
`DEFICONS_NATIVE_DIAGNOSTICS`.

## Result matrix

| Diagnostic | Component | Storage / repetition | Operations | Result | Guards / notes |
|---|---|---|---:|---|---|
| TestEmpty | VBCC runtime startup/shutdown | External ARexx, RAM executable | 1,100 | PASS | 1,000-run log completed |
| TestRead | DOS `Open`, bounded `Read`, EOF, close | RAM internal | 100 at each of 7 sizes | PASS | Leading/trailing guards unchanged |
| TestRead | DOS `Open`, bounded `Read`, EOF, close | RAM external ARexx | 100 single-iteration processes | PASS | Every END RC=0 |
| TestRead | DOS read | Disk internal | 100 at each of 7 sizes | PASS | 0, 1, 511, 512, 513, 1,024, 2,752 bytes |
| TestWrite | DOS `Write`, flush, close, read-back | RAM internal | 100 at each of 7 sizes | PASS | Source guards intact; exact lengths/content |
| TestWrite | DOS write | Disk internal | 100 at each of 7 sizes | PASS | Exact file lengths/content |
| TestCompare | VBCC `memcmp` | Internal stack + heap | 100 cycles | PASS | Equal/mismatch, odd/even, zero and 512-byte lengths |
| TestVerify | Actual production verification routine | RAM internal | 1,000 at each of 7 sizes | PASS | Equality plus first/middle/final mismatch, truncation and oversize |
| TestVerify | Actual production verification routine | Disk internal | 100 at each of 7 sizes | PASS | Equality and all negative cases |
| TestCopy | Actual production copy plus verification | RAM internal | 100 copies | PASS | 2,752-byte copies verified |
| TestAlloc | Allocate/fill/verify/free | RAM internal | 100 cycles, 7 sizes each | PASS | Leading/trailing guards unchanged |
| TestFileOps | Lock, SameLock, rename, delete, cleanup | RAM internal | 100 sequences | PASS | No retained files/directories |
| TestParser | Actual parser allocation/free | RAM internal | 100 parses | PASS | 124 types; all parser-owned memory released |
| TestTransaction | Actual staged restore/recovery/rollback | RAM fault injection | 8 scenarios | PASS | Retained recovery behavior covered |

## Original suspended task

The original crashed task remained observable while the diagnostics ran:

- task `406AB838`;
- stack 17,646 of 32,768 bytes in use;
- old stress job still running and blocked;
- return addresses `hunk 0 +$4342` and `+$4190` unchanged.

No task signal, forced close, memory write, requester dismissal or reboot was
performed. The CPU registers reported by WinUAE remain system/current-task
registers unless the original exception frame is independently recovered.

An `amiga_screenshot` attempt failed at the MCP image-serialization boundary.
No screenshot inspection is claimed from that failed call. The bounded
diagnostic jobs returned rc 0, their progress files completed, no new Software
Failure appeared in the available screen-text, and no test task remained.

## Resource result

An Amigent state snapshot was saved before the Stage B/transaction work. The
later comparison reported:

- Fast RAM free increased by 126.5 KB;
- largest Fast block decreased by 138.3 KB;
- no `Test*` task remained.

The retained old crashed `build/DefIconsCLI` process prevents a clean
system-wide leak classification. The small opposite changes do not establish
progressive loss and are confounded by Amigent jobs, ARexx, filesystem caching
and normal operating-system activity.

## Host validation and sanitizers

The complete host `make test` suite passed, including 39/39 BACKUP/RESTORE
filesystem scenarios. A byte-identical production rebuild completed without
warnings.

AddressSanitizer and UndefinedBehaviorSanitizer remain unavailable. The
installed MinGW GCC lacks `libasan` and `libubsan`; Clang is not installed.
MSVC is installed, but its sanitizer/runtime arrangement was not treated as a
substitute for the C/ABI configuration used by the VBCC diagnostic suite. No
host toolchain installation or reconfiguration was attempted.

## Interpretation

The tests weaken these hypotheses:

- DOS Read/Write defects at the bounded 512-byte operations;
- a direct defect in the production verification loop;
- a direct defect in the production copy routine;
- `memcmp` corruption for tested lengths and alignments;
- ordinary allocation corruption or 16-byte guard-region overwrites;
- native process startup/shutdown failures through ARexx;
- parser memory cleanup defects for repeated 124-type loads;
- the existing staged restore/recovery transaction itself.

The following remain unresolved:

- a defect in higher-level BACKUP/CLI interactions;
- the exact original exception PC and register frame;
- intermittent corruption outside the tested buffers;
- shared DOS/system resource effects over the original stress workflow;
- a launch mechanism or environment interaction not reproduced here;
- a rare issue requiring more than 1,000 isolated repetitions.

## Recommended next experiment

The smallest next combination is an isolated BACKUP transaction process that
uses the full production BACKUP function but omits RESTORE and command-line
dispatch, followed by an isolated RESTORE transaction process. Run each with
internal repetition and then external repetition, preserving the one failure
axis at a time.

Do not resume whole-application 300-cycle stress as the primary experiment.
The component evidence is retained, while the project is now classified
**READY WITH KNOWN LIMITATIONS**: the original JIT-enabled exception remains
unresolved, but the identical executable subsequently completed 300/300
BACKUP/RESTORE cycles with JIT disabled.
