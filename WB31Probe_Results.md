# WB31Probe investigation report

Date: 24 November 2026

## Result

`dos.library/ErrorOutput()` itself causes a reproducible illegal-instruction
Guru on the tested AmigaOS 3.1 68000 system. The failure occurs before any
`FPrintf()` call. The NDK maps the call to DOS vector `-1134`, and the AmigaOS
3.2 Autodoc marks it `(V47)`. The guest supplies DOS V40.3.

This is not a VBCC C-stdio defect in the tested operations:

- `printf()` and `fprintf(stderr, ...)` work.
- `ferror(stderr)` works.
- `Output()` works.
- `FPrintf()` with the valid handle returned by `Output()` works.
- C stdout and stderr continue to work around opening and closing
  `workbench.library`.
- A DOS V47 guard skips `ErrorOutput()` on V40 as intended.

The 24 November corrected build therefore no longer called `ErrorOutput()`.
Its diagnostic output used C `stderr`, while stdout continued to use
`Output()` or C stdout for actual command data. The later guarded V47 use is
recorded in the 26 November follow-up below.

## Probe build

The isolated probe is `WB31Probe.c`, built with `WB31Probe.mk`.

The 24 November 2026 source update raised the probe to 1.2.0 and added
independent C stdout, C stderr, combined C stream, native DOS Output, and
arbitrary return-code selectors. That source compiled successfully for 68000
with VBCC, but its new native Shell matrix was not executed because the saved
Amigent endpoint was unreachable during the update. The executed historical
results below refer to probe 1.1.0 unless explicitly marked otherwise.

New selectors:

```text
WB31Probe STREAM STDOUT
WB31Probe STREAM STDERR
WB31Probe STREAM BOTH
WB31Probe STREAM DOSOUTPUT
WB31Probe RETURN 0-255
```

The selectors produce distinct `WB31PROBE_STREAM` or `WB31PROBE_RETURN`
sentinels for redirected-file inspection. Return-code checking is performed
outside the probe by the AmigaShell test script.

```text
version: WB31Probe 1.1.0
compiler: VBCC +aos68k
CPU:      68000
flags:    -c99 -O2 -size
link:     -final -lamiga -lauto
```

The NDK declaration and implementation are:

```text
BPTR ErrorOutput(VOID);
jsr -1134(a6)
```

The same NDK maps:

```text
Output()  -> jsr  -60(a6)
VFPrintf  -> jsr -354(a6)
FPrintf   -> VFPrintf at -354
```

The authoritative AmigaOS 3.2 Autodoc describes `ErrorOutput` as
"Identify the programs' error output FileHandle (V47)". `SelectErrorOutput`
is not present in production source or the inspected NDK DOS prototype/pragma
tables.

## Independent selectors

The probe closes the log file after every marker, using DOS `Open`, `Write`
and `Close`, so the immediately preceding checkpoint does not depend on
buffered C stdio.

```text
WB31Probe TEST 5 OUTPUTHANDLE
WB31Probe TEST 5 ERRORHANDLE
WB31Probe TEST 5 FPRINTF
WB31Probe TEST 5 STDERR
WB31Probe TEST 5 GUARDEDERROR
```

- `OUTPUTHANDLE`: call `Output()` only.
- `ERRORHANDLE`: call `ErrorOutput()` only.
- `FPRINTF`: obtain `Output()`, verify it is non-zero, then call `FPrintf()`.
- `STDERR`: call `fprintf(stderr, ...)`.
- `GUARDEDERROR`: inspect `DOSBase->dl_lib.lib_Version` and call
  `ErrorOutput()` only for V47 or newer.

The original repeat and library-lifetime selectors remain available as tests
1-9.

## AmigaOS 3.1 results

The verified machine was the configured WinUAE target at `127.0.0.1`:

```text
AmigaOS 3.1
Exec      40.10
DOS       40.3
Kickstart 40.63
Workbench 38.36
workbench.library 40.5
CPU       68000
FPU       none
```

| Selector/test | Result |
|---|---|
| 1: C stdout | `rc=0`; final marker reached |
| 2: C stderr | `rc=0`; final marker reached |
| 3: stderr then stdout | `rc=0` |
| 4: stderr, `ferror(stderr)`, stdout | `rc=0`; `ferror=0` |
| `TEST 5 OUTPUTHANDLE` | `rc=0`; handle is valid |
| `TEST 5 ERRORHANDLE` | Guest daemon stopped/restarted; call never returned |
| `TEST 5 FPRINTF` | `rc=0`; `FPrintf` returned 38 |
| `TEST 5 STDERR` | `rc=0`; C stderr wrote 42 bytes |
| `TEST 5 GUARDEDERROR` | `rc=0`; skipped at DOS V40 |
| 6: Workbench open/close | `rc=0`; 40.5 opened and closed |
| 7: close, then C stdio | `rc=0` |
| 8: C stdio, then close | `rc=0` |
| 9: ten mixed repetitions | `rc=0` |
| tests 3/4 with `>file` | C stdout and stderr appeared in the Shell file |

Representative safe markers:

```text
WB31Probe VERSION=1.1.0 CPU_TARGET=68000 EXEC=40.10 DOS=40.3 SOFTVER=63 ATTNFLAGS=0
WB31Probe BEFORE TEST=5 OP=Output_handle RESULT=0
WB31Probe AFTER TEST=5 OP=Output_handle RESULT=1
WB31Probe FINAL TEST=5 OP=success RESULT=0
```

```text
WB31Probe BEFORE TEST=5 OP=FPrintf_valid_output RESULT=0
WB31Probe AFTER TEST=5 OP=FPrintf_valid_output RESULT=38
```

```text
WB31Probe BEFORE TEST=5 OP=fprintf_stderr RESULT=0
WB31Probe AFTER TEST=5 OP=fprintf_stderr RESULT=42
```

```text
WB31Probe SKIP TEST=5 OP=guarded_ErrorOutput_handle RESULT=40
WB31Probe FINAL TEST=5 OP=success RESULT=0
```

The raw selector logged immediately before the call, but the guest restarted
and the RAM-backed log could not be retrieved. The selector contains no
operation between returning from `ErrorOutput()` and its AFTER marker, and it
does not call `FPrintf()`. The disconnected daemon plus inability to reach an
AFTER marker therefore isolates the failure to entry into `ErrorOutput()`.

## Production source result

Before correction, `main.c` and `deficons_import_amiga.c` each contained a
local diagnostic handle helper:

```text
ErrorOutput()
if handle == 0: Output()
```

The zero-handle fallback did not make the call safe: the illegal instruction
is dispatched before a value can be returned and tested.

The call chain was:

1. Parse arguments with `ReadArgs`.
2. Probe and close `workbench.library`.
3. On OS 3.1 with `UNSAFE`, write the warning through C `stderr`.
4. Continue into the command.
5. For successful IMPORT, write “using database” through the native helper,
   which called `ErrorOutput()` unconditionally.
6. Error paths in other command families also called that helper.

A valid explicit-database `LIST FLAT` has no diagnostic helper call on its
success path. Reproducing the same Guru in the probe therefore did not by
itself prove that `ErrorOutput()` caused the prior LIST crash.

## Correction

Production diagnostics now pass through
`deficons_diagnostic_printf(format, ...)`:

```text
vfprintf(stderr, format, arguments)
ferror(stderr)
```

The helper does not fall back to `Output()`. Ordinary command data still uses
stdout (`printf`, `FPrintf(Output(), ...)`, or the JSON writer's DOS
`Write`). The Workbench V47 policy and `UNSAFE` override are unchanged.

## Updated production regression on AmigaOS 3.1

The corrected 68000 executable was tested from a disposable RAM drawer with:

- the archived 124-type `deficons.prefs`;
- the FLAC JSON fixture;
- generated output database and redirected output files.

| Scenario | Result |
|---|---|
| Valid command without `UNSAFE` | `rc=10`; V47 diagnostic; no database operation |
| No/invalid CLI arguments | `rc=10`; full C-stderr usage text |
| UNSAFE missing database | `rc=10`; warning plus DOS 205 diagnostic |
| LIST (124 types) | `rc=0` |
| LIST FLAT (124 types) | `rc=0`; all 124 names |
| LIST FLAT redirected five times | all five `rc=0` with return-code markers |
| JSON export redirected | `rc=0`; JSON prefix byte-identical to host |
| JSON import to disposable output | `rc=0`; output passed production verification |
| Imported database comparison | byte-identical to host merge result |

The redirected JSON export was 108,034 bytes, comprising the exact 107,733
host JSON bytes followed by the four UNSAFE warning lines. This OS 3.1 Shell's
`>file` syntax redirected both C stdout and C stderr into the same file.
That is an established shell/runtime limitation; production code does not
silently substitute `Output()` for C `stderr`.

## AmigaOS 3.2 exact rerun

The corrected exact binaries were rerun on the replacement WinUAE endpoint
identified by:

```text
workbench.library 47.42
dos.library       47.30
exec.library      47.10
icon.library      47.5
Kickstart         47.111
68030
```

The production binary SHA-256 was
`19F0B11F22691AEC67D32AE2A16004E37C43BA2998596A656B8C5BF0FCD6400C`.

The WB31Probe handle-only selector completed on OS 3.2:

```text
WB31Probe VERSION=1.1.0 CPU_TARGET=68000 EXEC=47.10 DOS=47.30 SOFTVER=111 ATTNFLAGS=32823
WB31Probe BEFORE TEST=5 OP=ErrorOutput_handle RESULT=0
WB31Probe AFTER TEST=5 OP=ErrorOutput_handle RESULT=1
WB31Probe FINAL TEST=5 OP=success RESULT=0
```

This confirms the version boundary: the same raw call faults before return
on DOS V40.3 and succeeds on DOS V47.30.

Production regression results:

| Scenario | Result |
|---|---|
| LIST FLAT on the 124-type database | `rc=0`; all 124 names |
| No CLI arguments | `rc=10`; complete diagnostic usage |
| Missing database | `rc=10`; DOS 205 diagnostic |
| Supported-version `UNSAFE` LIST FLAT | `rc=0`; no Workbench warning |
| Redirected JSON export | `rc=0`; 107,733 bytes |
| JSON import to disposable RAM output | `rc=0`; production verification passed |
| Redirected repeated LIST FLAT | three `rc=0` runs |

The OS 3.2 JSON export was byte-identical to the host export
(`78090458FA1C866A94D0183E2938681CDBDD098CD061042C65E853AC73D7BB30`).
The imported preferences were byte-identical to the host merge output
(`18C37E02D0A0523259C5BED2EDB8A329FE02E687843F6EA3BB2B9CA1A94B3359`).
All three redirected LIST outputs had the same SHA-256
(`298620689F03CE70BE93DD656B6C24A289AA9F62B81CAD87F3D3471DD00EE3AC`).
No Guru or guest reset occurred during this exact-binary matrix.

## 1.2.0 redirection extension status

The planned OS 3.1/3.2 experiment must independently run the five new
selectors:

1. normal invocation without redirection;
2. stdout-only `>file`;
3. stderr-only `>file`;
4. combined C stdout/stderr `>file`;
5. combined output with any separate error-redirection syntax accepted by
   the installed Shell.

Candidate Shell spellings must first be checked for acceptance; `*>file` and
`2>file` must not be assumed to have the same meaning on the tested Shell.
`WB31Probe RETURN 5` provides an output-independent return-code marker.

No new 1.2.0 redirection result is reported in this update. `build/WB31Probe`
was rebuilt successfully, but the configured Amigent endpoint timed out and
the target identity could not be re-established.

## Conclusion

Confirmed:

- `ErrorOutput()` is a V47 API and a direct illegal-instruction hazard on DOS
  V40.3.
- The production source had an accidental dependency on it.
- C `stderr` is a working compatible replacement in the tested OS 3.1
  operations.
- The corrected binary completes the targeted IMPORT, LIST, JSON and error
  paths on this OS 3.1 test guest.

Remaining limits:

- `UNSAFE` is a crash-risk override, not an AmigaOS 3.1 support declaration.
- The original LIST crash was not isolated to a single function before the
  source/layout change; the successful retest does not establish a historical
  instruction-level root cause.
- Features and icon formats requiring the intentional V44/V47 policies remain
  governed by those checks.

## 26 November 2026 production follow-up

DefIconsCLI 0.8.0 now guards the diagnostic use of `ErrorOutput()` by DOS V47.
On the configured AmigaOS 3.2 Shell, the native call and separate `*>` error
redirection were verified: failed exports produced an empty `>` data file and
a complete `*>` error file with return 10. Ordinary `>` alone redirected both
channels into one file, which is deliberate Shell behavior. DOS V40 retains
the flushed C `stderr` fallback and never enters the V47 vector.
