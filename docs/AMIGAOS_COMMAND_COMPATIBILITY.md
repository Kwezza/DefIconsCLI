# DefIconsCLI command-level AmigaOS compatibility

**Historical audit:** The command matrix and JSON syntax reflect the
24 November 2026 implementation, before later INI and TEST changes. Its
theoretical older-OS analysis is not current support policy or validation;
see [project status](PROJECT_STATUS.md) and production source.

Date: 24 November 2026

## Scope

This document distinguishes:

- **current executable policy**: every command currently requires
  `workbench.library` V47 unless the process-local `UNSAFE` override is used;
- **theoretical API compatibility**: the oldest AmigaOS library generation
  that the existing command implementation appears able to call if the
  application-level Workbench guard were made command-specific;
- **experimentally verified compatibility**: a result obtained by executing
  the corrected binary on an identified guest.

The theoretical column is not a support statement. In particular, `UNSAFE`
does not establish support on AmigaOS 3.1, and no change to the production
guard is recommended from this investigation alone.

The audit covers the production executable assembled by
`make`, including its VBCC C startup, shared command parsing, database loading,
deferred icon resolver and command implementations. Host-only JSON utilities
are excluded.

## Executive findings

1. `workbench.library` V47 is an application policy, not a function-vector
   dependency. DefIconsCLI only opens the library, reads its public
   `lib_Version`/`lib_Revision` fields, and closes it. No Workbench function is
   called.
2. `icon.library` is not opened at process startup and is not needed for
   database-only EXPORT, IMPORT, DELETE, LIST, LIST FLAT or LIST VERBOSE.
3. Icon inspection and CLONEICON need the V34
   `GetDiskObject`/`FreeDiskObject` interface. The global DOS V36 parser makes
   AmigaOS 2.0 the theoretical executable floor, not AmigaOS 1.3.
4. SETICON and SETTOOL intentionally require `icon.library` V44. Their
   install path calls `PutIconTagList` with
   `ICONPUTA_PreserveOldIconImages`. The guard is applied to DRYRUN as well as
   APPLY/SAVE so all mutation modes share one policy.
5. The DefIcons database format is not selected from an installed provider
   version. It is a locally parsed, bounded HUNK/record profile. Current
   production acceptance fully understands the AmigaOS 3.2 profile only;
   other historical files may share framing but are outside the current
   identity/opcode contract.
6. The corrected production binary's targeted AmigaOS 3.1 database-only tests
   passed under `UNSAFE`: LIST, LIST FLAT, JSON export and JSON import. Those
   tests establish useful evidence, not an official AmigaOS 3.1 support level.
7. The V47 guard remains appropriate until each proposed older-OS command
   family has an explicit version check, a clean-shell output contract, and
   native regression evidence.

## Indirect startup dependencies

Before dispatch, every invocation performs:

- VBCC C-runtime startup and DOS-based command processing;
- `GetArgStr` and `ReadArgs` (`dos.library` V36);
- `FreeArgs` for successful parses;
- `OpenLibrary("workbench.library", 0)`, library-node field reads and
  `CloseLibrary` (`exec.library`, V30);
- a C `stderr` diagnostic when the Workbench decision is rejected or
  overridden;
- command dispatch, followed by command-specific database and icon work.

The executable also uses C `stdout`/`stderr` and the normal VBCC file
descriptors. The linked C startup therefore remains part of each command's
compatibility surface even when the application does not call an Amiga
library vector directly.

### Current guard versus command need

The startup guard runs before database reads and icon opening. With a
below-V47 `workbench.library`, a command without `UNSAFE` returns 10 without
performing its operation. Consequently, every current command has an
**effective current minimum of Workbench V47**, even where its implementation
requires only DOS V36 and memory/C-library facilities.

## Command-level dependency matrix

In this table, "theoretical" assumes a future command-specific replacement of
the global Workbench gate. It does not assume that the existing binary has
been relaxed. "Verified" records executed native tests of the corrected
binary.

| Command or mode | Amiga APIs/libraries used by the operation | Minimum library versions | Workbench needed by implementation? | icon.library needed? | Mutates files/system state? | 3.2-specific dependency | Older-API alternative | Theoretical earliest | Verified |
|---|---|---|---|---|---|---|---|---|---|
| `EXPORT JSON [TYPE=...]` | Global startup; DOS `Open/Read/Close/Output/Write/Flush/IoErr`; parser/serializer in memory | DOS V36; Exec V30 for global probe | Only current policy probe | No | Reads database and writes stdout | None in the data path. Write-time rule-length checks are not used by export | Native DOS output and older DB-read APIs are already used | AmigaOS 2.0, with compatible DefIcons HUNK data and validated runtime startup | AmigaOS 3.1 `UNSAFE` and AmigaOS 3.2 |
| `IMPORT JSON ...` (FIRST/LAST/BEFORE/AFTER/REPLACE) | Global startup; DOS file/lock APIs, `SameLock`, `CreateDir`, `Write`, `Flush`, `Rename`, `DeleteFile`, stdout formatting | DOS V36 | Only current policy probe | No | Yes: creates a new explicit OUTPUT and staging directory; protected against ENV:/ENVARC: and overwrite | The resulting database is rejected if an AmigaOS 3.2 Advanced Settings rule-length policy is violated | The copy/merge/staging algorithm is DOS V30/V36-era; no newer vector is evident. The 3.2 rule-limit policy can be retained as a separate semantic choice | AmigaOS 2.0, subject to filesystem, DB-format and 3.2 output-policy decisions | AmigaOS 3.1 `UNSAFE`; previous corrected AmigaOS 3.2 run |
| `DELETE TYPE=...` | Same as IMPORT's database read, validation, staging and replacement machinery; JSON input is not required | DOS V36 | Only current policy probe | No | Yes: creates a new explicit OUTPUT; never installs it | Same 3.2 editor rule-length check on resulting database | Same as IMPORT | AmigaOS 2.0 theoretically | Not independently executed in the latest corrected-binary 3.1/3.2 matrix |
| `LIST` / `LIST FLAT` / `LIST VERBOSE` | Global startup; DOS `Open/Read/Close/IoErr`; C stdout/flush | DOS V36 | Only current policy probe | No | Read-only; stdout only | None in parser/list output | Already uses older APIs | AmigaOS 2.0, with supported database profile | LIST/FLAT on AmigaOS 3.1 `UNSAFE`; FLAT on AmigaOS 3.2 |
| `LIST ICONS` | Database path plus resolver; `Lock`, `Open`, `NameFromLock`, `GetDiskObject`, `FreeDiskObject` | DOS V36; icon V34 | Only current policy probe | Yes | Read-only | None in icon calls; depends on installed icon files and scope layout | `GetDiskObject` is already V34. The optional resolver could be split from DB-only LIST | AmigaOS 2.0 with icon.library V34+ and required directory layout | No targeted 3.1 pass |
| `LIST INHERITED` | Same resolver path as LIST ICONS | DOS V36; icon V34 | Only current policy probe | Yes | Read-only | None in API calls; assumes DefIcons inheritance metadata and icon roots | Same as LIST ICONS | AmigaOS 2.0 with icon.library V34+ | No targeted 3.1 pass |
| `CHECK [VERBOSE] [TYPE=...]` | Parsed database plus icon resolver and optional Default Tool `Open/Close`; compatibility scan | DOS V36; icon V34 | Only current policy probe | Yes | Read-only | Reports the 3.2 editor rule-length policy; does not need the 3.2 editor to parse | Findings for 3.2 UI safety can be labeled by semantic policy; older icon inspection APIs already suffice | AmigaOS 2.0 with icon.library V34+ and icon/ENV layout | OS 3.1 opened icon.library 40.1 in an earlier run, but not a complete corrected-binary compatibility pass |
| `INFO TYPE=...` | Database parser/resolver, active and persistent icon resolution, `GetDiskObject` metadata | DOS V36; icon V34 | Only current policy probe | Yes | Read-only | None in API calls | Same as resolver commands | AmigaOS 2.0 with icon.library V34+ | No targeted 3.1 pass |
| `CLONEICON DRYRUN` | Resolver; target/path inspection; icon load for source metadata; directory/path DOS operations | DOS V36; icon V34 | Only current policy probe | Yes | No command output beyond stdout; inspection only | Assumes ENV:/ENVARC: DefIcons icon scopes. No 3.2-only library call | Already mostly V30/V36 and V34 icon calls | AmigaOS 2.0 with icon.library V34+ | No targeted 3.1 pass |
| `CLONEICON APPLY` | CLONEICON plus byte copy, `Flush`, temporary directory, `Rename/DeleteFile` | DOS V36; icon V34 | Only current policy probe | Yes | Writes `ENV:Sys/def_<type>.info`; rollback/cleanup | Depends on active ENV semantics, not a V47 API | An older eager ENV configuration may change persistence behavior, but the used vectors exist | AmigaOS 2.0 theoretically; environment topology must be verified | No targeted 3.1 pass |
| `CLONEICON SAVE` | CLONEICON APPLY plus persistent `ENVARC:Sys` and active activation | DOS V36; icon V34 | Only current policy probe | Yes | Writes persistent and active icons with verification | Depends on the 3.2-era lazy `ENV:`/archive design rationale, though file operations themselves are older | Could use configuration-specific active/persistent mapping | AmigaOS 2.0 theoretically, but behavior is not safe to infer | No targeted 3.1 pass |
| `SETICON ... DRYRUN` | Resolver and source-icon inspection; mutation decision path | DOS V36; icon V34 functions used, V44 policy imposed | Only current policy probe plus V44 mutation policy | Yes | Read-only in DRYRUN | V44 is an intentional mutation-family requirement even though no write occurs | A future decision could separate DRYRUN from APPLY/SAVE; not changed now | icon.library V44, with base DOS V36; no OS release mapping is claimed here | No older-than-3.2 pass |
| `SETICON APPLY/SAVE [REPLACE] [USESOURCE]` | Above plus `PutIconTagList`, old-image preservation tag, staging, rename, backup and rollback | DOS V36; icon V44 | Only current Workbench policy | Yes; V44 is genuinely used | Writes ENV:, and for SAVE ENVARC:; may replace and create backups | V44 tagged icon write behavior; Workbench V47 remains a separate policy | `PutDiskObject` exists on older icon versions, but is not a drop-in alternative because current preservation/format contract is tag-driven | icon.library V44 plus DOS V36 | AmigaOS 3.2 only verified mutation family |
| `SETTOOL ... DRYRUN` | Same resolver and mutation analysis as SETICON; validates Default Tool path | DOS V36; V44 policy imposed | Only current policy probe | Yes | No file modification in DRYRUN | Same V44 mutation-family policy | Same policy separation question as SETICON DRYRUN | icon.library V44 plus DOS V36 | No older-than-3.2 pass |
| `SETTOOL APPLY/SAVE [REPLACE]` | DiskObject load, Default Tool replacement or explicit CLEAR, `PutIconTagList`, staging/semantic verification/backup | DOS V36; icon V44 | Only current Workbench policy | Yes | Writes ENV:, and for SAVE ENVARC: | V44 tagged icon write behavior | Older raw editing would bypass current format-safety and verification contract and is not recommended | icon.library V44 plus DOS V36 | AmigaOS 3.2 only verified mutation family |

The import/delete "3.2-specific" entry is a database semantic policy, not an
OS vector. Read-only commands intentionally do not reject long escaped rule
operands merely because they are unsafe in the AmigaOS 3.2 Advanced Settings
editor.

## Library dependency analysis

### workbench.library V47

The V47 requirement is deliberately conservative:

- the officially supported installed DefIcons/DefaultIcons editor environment
  is AmigaOS 3.2;
- DefIcons database modifications are checked against a known unsafe long-rule
  condition in that editor's Advanced Settings UI;
- startup fails closed before a database, icon or mutation operation;
- `UNSAFE` provides a local experiment path without turning old behavior into
  support.

It is **not** required by the function table. The implementation opens
`workbench.library` with version zero, reads two fields, and closes it.
Kickstart/Exec/DOS versions are diagnostic only and are not substituted for
the Workbench version.

This global requirement is consequently not inherent to LIST, EXPORT, or
database conversion. A future command-level policy could retain V47 by
default, and admit explicitly audited database-only commands on older DOS
after their complete call paths and output behavior are verified.

### icon.library V44

DefIconsCLI opens `icon.library` with version zero and intentionally defers
the open until a resolver-backed command. Commands that parse, list, import,
delete or export the preferences database do not call it at all.

Resolver-backed read operations use:

- `GetDiskObject` (V34);
- `FreeDiskObject` (V34);
- fields and arrays in the returned `DiskObject`.

These read functions do not justify V44. They are present in the older
Kick/Workbench icon interface and make no V44 call.

SETICON and SETTOOL use:

- `GetDiskObject` to load the source;
- mutation of the in-memory `do_DefaultTool` when appropriate;
- `PutIconTagList` to write a staging icon;
- `ICONPUTA_PreserveOldIconImages=TRUE`;
- another `GetDiskObject`/`FreeDiskObject` pass to verify the staged result.

The tagged write and preservation feature are the V44 boundary. Calling an
older `PutIconTagList`/tag contract is not safe; replacing it with an older
writer could change image preservation and unsupported icon-format behavior.
The V44 guard therefore remains even though it is more restrictive than the
read-only resolver API.

The guard is operation-family level rather than mode level: DRYRUN is
rejected on V34-V43 as well. That is deliberate in the current code, while a
future product could separately choose to permit read-only mutation previews.

### Other minimum versions

- **dos.library V36** is the effective common API floor. `ReadArgs`,
  `GetArgStr`, `FreeArgs`, `NameFromLock`, `SameLock`, `Flush` and
  `AllocDosObject/FreeDosObject` appear directly or through command helpers.
- Basic file I/O (`Open`, `Close`, `Read`, `Write`, lock and directory
  operations) uses V30-era vectors.
- `FPrintf`/`VFPrintf` require V36 where used, but no longer call
  `ErrorOutput()`.
- **exec.library V30** supplies `OpenLibrary` and `CloseLibrary`; the
  executable reads public library-base fields.
- No other application-opened library has a minimum declared.

There is no independent "AmigaOS 3.2 API minimum" for the database parser.
The 3.2-specific behavior is a safety policy around editor output and the
installed 3.2 Workbench environment.

## DefIcons database and implementation assumptions

DefIconsCLI reads a file, not an operating-system service. Default input
selection is:

1. `ENV:deficons.prefs`;
2. `ENVARC:deficons.prefs`;
3. `SYS:Prefs/Env-Archive/deficons.prefs`.

An explicit `DATABASE=<path>` disables this fallback order.

The current parser accepts a bounded profile of:

- one HUNK data/code payload;
- DefIcons packed records;
- globally unique type names;
- supported action opcodes 0-8 and 20;
- a complete, valid hierarchy.

There is no file format version that identifies the producing OS. Historical
fixtures from OS 3.9, OS 4, DefIcons44, AROS and Scalos can share the outer
framing, but are not accepted by the production model when duplicate-name
identity or unsupported opcodes make the semantics ambiguous. Reading bytes is
not equivalent to understanding the installed DefIcons evaluator.

Icon commands additionally assume:

- active root `ENV:Sys`;
- persistent root `ENVARC:Sys`;
- files named `def_<type>.info`;
- a Default Tool and DiskObject readable by `icon.library`;
- inheritance derived from the parsed parent indexes.

These are filesystem/configuration assumptions, not proof that a running
DefIcons provider or Workbench icon cache is at a particular version.

## Output redirection

### Corrected production behavior

The removed `ErrorOutput()` vector was DOS V47 and caused the isolated OS 3.1
illegal-instruction failure. Production diagnostics now use VBCC C `stderr`
through `deficons_diagnostic_printf`; the Workbench diagnostic also accepts
and writes a C `FILE *stderr` stream. Ordinary command data remains on stdout:

- LIST reports use C `stdout`;
- JSON export writes to `Output()` through DOS `Write`;
- IMPORT/DELETE human reports use `FPrintf(Output(), ...)`;
- no diagnostic helper falls back to `Output()`.

This preserves separation in the process-level C streams. It does **not**
guarantee that an old AmigaDOS Shell gives the two streams distinct
file handles. The recorded OS 3.1 result established that `>file` captured
both C stdout and C stderr, producing a valid JSON prefix followed by four
`UNSAFE` warning lines.

### WB31Probe 1.2 cases

WB31Probe now includes independent, uniquely tagged selectors:

```text
WB31Probe STREAM STDOUT
WB31Probe STREAM STDERR
WB31Probe STREAM BOTH
WB31Probe STREAM DOSOUTPUT
WB31Probe RETURN <0-255>
```

They test:

- C stdout alone;
- C stderr alone;
- combined C stdout and stderr;
- native `Output()` plus `FPrintf`;
- normal process return-code propagation.

The older 1-9 tests remain for raw/guarded `ErrorOutput`, valid DOS output,
workbench-library lifetime and repetition.

The planned native matrix is:

```text
WB31Probe STREAM STDOUT
WB31Probe STREAM STDERR
WB31Probe STREAM BOTH
WB31Probe STREAM DOSOUTPUT
WB31Probe STREAM BOTH >RAM:wb31-stdout.txt
WB31Probe STREAM BOTH >RAM:wb31-all.txt *>RAM:wb31-errors.txt
WB31Probe STREAM BOTH 2>RAM:wb31-errors.txt >RAM:wb31-stdout.txt
WB31Probe RETURN 5
```

The second and third commands deliberately represent separate-redirection
spellings that must be accepted by the tested Shell before their results may
be interpreted. If a spelling is rejected or parsed as a command argument,
that is a syntax result, not evidence about stream inheritance.

At the date of this audit, only the original 1.1.0 `>file` observations are
executed. WB31Probe 1.2.0 compiled successfully but the configured guest was
unreachable, so the added independent Shell matrix is documented but not
claimed as passed.

### Preserving machine-readable JSON

On a normal supported V47 launch there is no compatibility warning, so JSON
stdout is clean unless a command produces a diagnostic. On V40-V46 under
`UNSAFE`, the warning is unavoidable and the OS 3.1 Shell's ordinary
`>file` merges it into the redirection target.

A future command-level older-OS design must therefore define an explicit
machine-readable-output contract. Candidate approaches, requiring tests on
the target Shell and VBCC:

- support a tested separate error-redirection syntax without changing
  production output;
- write warnings only for accepted pure diagnostic commands and require
  `UNSAFE` output to remain human-readable;
- add an explicit machine-output mode/file destination, with diagnostics kept
  to an independently testable stream;
- if separate Shell streams cannot be obtained, document that redirection is
  not a byte-clean extraction path for an `UNSAFE` invocation.

Parsing or stripping a warning from the JSON file is not an acceptable
application-level guarantee because the parser would then depend on text
format and buffering order.

## Review of the ErrorOutput compatibility changes

The diagnostic change removes:

- local `diagnostic_output()` helpers in `main.c` and
  `deficons_import_amiga.c`;
- all production calls to `dos.library/ErrorOutput()`;
- fallback from an error stream to stdout.

It replaces those calls with `deficons_diagnostic_printf`, which validates a
format, uses `vfprintf(stderr, ...)`, checks `ferror(stderr)`, and returns
failure if the stream reports an error.

Findings:

- **Return codes:** command result mappings in main and the import/delete
  status-to-return-code mappings are unchanged by the output replacement.
  Workbench rejection remains 10.
- **stdout data paths:** JSON `Write(Output())`, LIST C stdout, and
  IMPORT/DELETE `FPrintf(Output(), ...)` reports are unchanged. No
  diagnostic call was moved into those paths.
- **Diagnostics:** text is preserved for the replaced call sites, and both
  stream errors and argument/write failures still use C stderr.
- **Database processing:** no comparison, parse, merge, serialization,
  positioning, validation or file transaction logic was changed by the
  ErrorOutput substitution itself.
- **Handle safety:** the zero-handle fallback is gone. More importantly, the
  formerly unconditional V47 vector call is gone, so a below-V47 DOS never
  has to return a handle before code can inspect it.

Outstanding risks:

- Not all diagnostic producers use the central helper. Workbench compatibility
  printing and several icon/clone/command paths call `fprintf(stderr, ...)`
  directly. They no longer call ErrorOutput, but "all diagnostics are
  centralized" would overstate current behavior.
- C stdio is separate from DOS output semantically, yet OS 3.1 Shell
  redirection merged stdout/stderr for `>file`.
- C `stderr` may be buffered differently from native DOS `FPrintf`; a crash
  after an error can lose a final diagnostic that a direct DOS write might
  have delivered.
- The helper's failure is often not propagated by callers because existing
  command return-code precedence is preserved. This is an existing broad
  diagnostic-output policy, not a new database-processing defect.
- The working tree contains other concurrent command feature work. This review
  attributes no unrelated CHECK/DB/mutation logic to the ErrorOutput fix.

## Native verification status

### Executed

- WB31Probe 1.1.0 isolated `ErrorOutput()`:
  raw DOS V40.3 entry did not return; guarded V40 skipped; C stdout/stderr and
  DOS `Output()`/`FPrintf()` completed.
- Corrected DefIconsCLI on AmigaOS 3.1 with `workbench.library` 40.5, Exec
  40.10 and DOS 40.3:
  valid guard rejection, usage/error paths, LIST, LIST FLAT, repeated FLAT,
  JSON export and JSON import to a disposable RAM output passed.
- The corrected JSON export contained exact host JSON bytes followed by the
  four `UNSAFE` warning lines under OS 3.1 `>file`.
- A corrected-binary AmigaOS 3.2 rerun is recorded in
  `WB31Probe_Results.md`: V47 `ErrorOutput()` returned, and corrected
  production LIST/error/redirected JSON/import tests passed.

### Not executed as part of this update

- WB31Probe 1.2.0's new independent Shell matrix.
- A fresh full AmigaOS 3.2 regression using the just-built local production
  and probe binaries.

The configured Amigent target could not be reached at the saved endpoint
during this investigation, and no alternate/fleet target was used. No current
pass is inferred from earlier binaries or test artifacts.

## Recommended future introduction strategy

1. Retain the global V47 guard and `UNSAFE` override until command-level
   support is deliberately released.
2. First define a database-only tier: EXPORT, IMPORT, DELETE, LIST,
   LIST FLAT and LIST VERBOSE.
3. Add per-command API floors, rather than checking scattered vectors:
   global DOS V36 plus the existing Workbench probe/policy decision.
4. Keep SETICON/SETTOOL behind icon.library V44. Decide separately whether
   their DRYRUN may be previewed on V34-V43.
5. Keep resolver-backed operations behind at least icon.library V34 and
   separately verify DefIcons icon-root and ENV:/ENVARC: behavior on each OS.
6. Preserve an explicit "current installed V47 policy" path for write
   operations involving the AmigaOS 3.2 editor rule-length constraint.
7. Add native command-family tests for:
   - guard/no-guard behavior;
   - missing icon.library;
   - icon V40 read path and V43 mutation refusal;
   - DOS V40 startup and C return codes;
   - clean JSON with each Shell redirection form;
   - ENV/ENVARC aliases and active/persistent write semantics.
8. Only after these tests pass should a command advertise an older support
   floor. The `UNSAFE` warning should remain distinct from that support claim.

