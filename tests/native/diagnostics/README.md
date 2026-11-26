# Native component diagnostics

These executables isolate the native runtime, DOS I/O, memory comparison,
production verification/copy routines, parser and transaction paths used by
BACKUP and RESTORE. They are not part of `make test` and do not modify the
production command.

Build with the production VBCC configuration:

```text
make test-native-diagnostics
```

This builds `build/native-diagnostics` with `-cpu=68000 -O2 -size` and also
builds the existing native transaction/fault-injection harness.

## Programs

| Program | Purpose | Invocation |
|---|---|---|
| `TestEmpty` | C runtime and process lifecycle only | `TestEmpty` |
| `TestAlloc` | 16-byte through 64-KiB allocations, fill and guards | `TestAlloc ROOT ITERATIONS` |
| `TestRead` | DOS Read at 0, 1, 511, 512, 513, 1,024 and 2,752 bytes | `TestRead ROOT ITERATIONS` |
| `TestWrite` | DOS Write, close and read-back at the same sizes | `TestWrite ROOT ITERATIONS` |
| `TestCompare` | Runtime `memcmp` for zero through 512 bytes and varied alignment | `TestCompare ROOT ITERATIONS` |
| `TestVerify` | Actual production `output_bytes_equal`; equality and negative cases | `TestVerify ROOT ITERATIONS` |
| `TestCopy` | Actual production `copy_file` plus production verification | `TestCopy ROOT ITERATIONS` |
| `TestFileOps` | Create, lock, unlock, rename, delete and directory cleanup | `TestFileOps ROOT ITERATIONS` |
| `TestParser` | Actual production parser and parser-owned allocation cleanup | `TestParser DATABASE ROOT ITERATIONS` |
| `TestTransaction` | Existing production rollback/fault-injection harness | `TestTransaction VALID.prefs ALTERNATE.prefs` |

`TestVerify` and `TestCopy` link a diagnostic-only build of
`src/deficons_backup_amiga.c`. The wrapper exports are compiled only with
`DEFICONS_NATIVE_DIAGNOSTICS`; the normal `DefIconsCLI` executable is unchanged.

`ExternalDiagnostics.rexx` repeats one process externally:

```text
RX ExternalDiagnostics.rexx RAM:DefIconsNativeDiag TestEmpty 100
RX ExternalDiagnostics.rexx RAM:DefIconsNativeDiag TestRead 100
```

Use a verified disposable `RAM:` or `Work:` root. The diagnostics do not access
installed `ENV:`, `ENVARC:` databases, icons, startup files or assignments.

## Progress and failure interpretation

Internal diagnostics flush their `*.progress` files after each operation
marker. The external ARexx driver records one BEGIN/END pair per process.
Return code 0 means all requested cases passed; 10 is invalid setup/usage; 20
is a diagnostic assertion or operating-system failure.

PASS/PASS, PASS/FAIL, FAIL/PASS and FAIL/FAIL internal/external results help
separate process accumulation from startup/shutdown effects. Passing these
tests does not prove that the complete application is defect-free.

While an extended native job runs, the supervising agent must monitor its
progress and capture a screenshot plus task state whenever it stops advancing
or exceeds its measured normal duration. Do not dismiss a Software Failure or
reboot automatically.
